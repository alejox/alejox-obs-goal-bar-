#include "obs/goal_actions.hpp"

#include "core/goal_settings.hpp"
#include "obs/obs_shutdown.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>

#include <algorithm>
#include <climits>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace goalbar::obs {
namespace {

constexpr const char *kGroupKey = "goal_actions";
constexpr const char *kCelebrateKey = "celebrate";
constexpr const char *kShowSourceKey = "show_source";
constexpr const char *kShowSecondsKey = "show_seconds";
constexpr const char *kAutoNextKey = "auto_next";
constexpr const char *kSwitchSceneKey = "switch_scene";
constexpr const char *kReturnSecondsKey = "return_seconds";
constexpr const char *kSaveReplayKey = "save_replay";
constexpr const char *kReplayDelayKey = "replay_delay";
constexpr const char *kScreenshotKey = "take_screenshot";
constexpr const char *kSoundKey = "goal_sound";
constexpr const char *kSoundVolumeKey = "goal_sound_volume";
constexpr const char *kSoundMonitorKey = "goal_sound_monitor";
constexpr const char *kSoundFilter = "Audio (*.mp3 *.wav *.ogg *.oga *.flac *.m4a *.aac *.opus);;All files (*.*)";
constexpr const char *kTestKey = "test_celebration";
constexpr const char *kMediaEndedSignal = "media_ended";

// Audio and video sources play once and hide when they end; anything else
// (images, text, browser sources) stays up for "Show for (seconds)".
bool is_media_source(obs_source_t *source)
{
	const char *id = obs_source_get_unversioned_id(source);
	const bool player = id && (std::strcmp(id, "ffmpeg_source") == 0 || std::strcmp(id, "vlc_source") == 0);
	return player && (obs_source_get_output_flags(source) & OBS_SOURCE_CONTROLLABLE_MEDIA) != 0;
}

// A looping media never sends media_ended. ffmpeg_source calls the setting
// "looping", vlc_source "loop".
bool media_loops(obs_source_t *source)
{
	const char *id = obs_source_get_unversioned_id(source);
	const char *key = id && std::strcmp(id, "vlc_source") == 0 ? "loop" : "looping";
	obs_data_t *settings = obs_source_get_settings(source);
	const bool loops = obs_data_get_bool(settings, key);
	obs_data_release(settings);
	return loops;
}

// --- Scene item visibility, always on the UI thread ---------------------------

bool collect_items(obs_scene_t *, obs_sceneitem_t *item, void *param);

struct ItemSearch {
	obs_source_t *target;
	std::vector<obs_sceneitem_t *> items; // referenced
};

bool collect_items(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
	auto *search = static_cast<ItemSearch *>(param);
	if (obs_sceneitem_get_source(item) == search->target) {
		obs_sceneitem_addref(item);
		search->items.push_back(item);
	}
	if (obs_sceneitem_is_group(item))
		obs_sceneitem_group_enum_items(item, collect_items, param);
	return true;
}

bool search_scene(void *param, obs_source_t *scene_source)
{
	if (obs_scene_t *scene = obs_scene_from_source(scene_source))
		obs_scene_enum_items(scene, collect_items, param);
	return true;
}

// Items are collected first and changed after the enumeration, so no scene
// lock is held while visibility signals run.
void set_visible_everywhere(obs_source_t *target, bool visible)
{
	ItemSearch search{target, {}};
	obs_enum_scenes(search_scene, &search);
	for (obs_sceneitem_t *item : search.items) {
		obs_sceneitem_set_visible(item, visible);
		obs_sceneitem_release(item);
	}
}

struct VisibilityTask {
	obs_weak_source_t *target; // owned reference
	bool visible;
	bool restart_media;
};

void run_visibility_task(void *param)
{
	auto *task = static_cast<VisibilityTask *>(param);
	if (obs_source_t *target = obs_weak_source_get_source(task->target)) {
		set_visible_everywhere(target, task->visible);
		if (task->restart_media)
			obs_source_media_restart(target);
		obs_source_release(target);
	}
	obs_weak_source_release(task->target);
	delete task;
}

void queue_visibility(obs_weak_source_t *target, bool visible, bool restart_media)
{
	obs_weak_source_addref(target);
	obs_queue_task(OBS_TASK_UI, run_visibility_task, new VisibilityTask{target, visible, restart_media}, false);
}

} // namespace

// --- Frontend actions, always on the UI thread --------------------------------

// Owned by GoalActions and by every queued task, so a task may outlive it.
// Only touched on the UI thread.
struct FrontendState {
	obs_weak_source_t *previous = nullptr; // the scene to return to
	obs_weak_source_t *switched = nullptr; // the scene we switched to
	bool replay_warned = false;

	void forget()
	{
		obs_weak_source_release(previous);
		obs_weak_source_release(switched);
		previous = switched = nullptr;
	}
	~FrontendState() { forget(); }
};

namespace {

// Remembers the scene to return to, unless the program already shows the
// target (a restarted run): then the earlier one is kept.
void switch_scene(FrontendState &state, const std::string &scene)
{
	obs_source_t *target = obs_get_source_by_name(scene.c_str());
	if (!target || !obs_source_is_scene(target)) {
		obs_log(LOG_WARNING, "goal action: scene '%s' not found", scene.c_str());
		obs_source_release(target);
		return;
	}
	obs_source_t *current = obs_frontend_get_current_scene();
	if (current != target) {
		obs_weak_source_release(state.previous);
		state.previous = current ? obs_source_get_weak_source(current) : nullptr;
	}
	obs_weak_source_release(state.switched);
	state.switched = obs_source_get_weak_source(target);
	// In Studio Mode OBS applies this to the Preview, like any scene click.
	obs_frontend_set_current_scene(target);
	obs_source_release(current);
	obs_source_release(target);
}

// Returns only if the program still shows the scene we switched to: a scene
// the user picked meanwhile wins.
void return_scene(FrontendState &state)
{
	obs_source_t *current = obs_frontend_get_current_scene();
	obs_source_t *previous = obs_weak_source_get_source(state.previous);
	if (current && previous && obs_weak_source_references_source(state.switched, current))
		obs_frontend_set_current_scene(previous);
	obs_source_release(previous);
	obs_source_release(current);
	state.forget();
}

void save_replay(FrontendState &state)
{
	if (obs_frontend_replay_buffer_active()) {
		obs_frontend_replay_buffer_save();
		state.replay_warned = false;
	} else if (!state.replay_warned) {
		obs_log(LOG_WARNING, "goal action: replay buffer not active, no clip saved");
		state.replay_warned = true;
	}
}

struct FrontendTask {
	std::shared_ptr<FrontendState> state;
	ActionCommand command;
	std::string scene; // for SwitchScene
};

void run_frontend_task(void *param)
{
	std::unique_ptr<FrontendTask> task(static_cast<FrontendTask *>(param));
	if (obs_shutting_down())
		return;
	switch (task->command) {
	case ActionCommand::SwitchScene:
		switch_scene(*task->state, task->scene);
		break;
	case ActionCommand::ReturnScene:
		return_scene(*task->state);
		break;
	case ActionCommand::SaveReplay:
		save_replay(*task->state);
		break;
	case ActionCommand::TakeScreenshot:
		obs_frontend_take_screenshot();
		break;
	default:
		break;
	}
}

// --- Properties ---------------------------------------------------------------

struct SourceList {
	obs_source_t *owner;
	std::vector<std::string> names;
};

bool collect_source_name(void *param, obs_source_t *source)
{
	auto *list = static_cast<SourceList *>(param);
	const char *name = obs_source_get_name(source);
	if (source != list->owner && name && *name)
		list->names.emplace_back(name);
	return true;
}

bool show_source_changed(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	const bool has_source = *obs_data_get_string(settings, kShowSourceKey) != '\0';
	obs_property_set_visible(obs_properties_get(props, kShowSecondsKey), has_source);
	return true;
}

bool auto_next_changed(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	obs_property_set_visible(obs_properties_get(props, settings_key::kStep),
				 obs_data_get_bool(settings, kAutoNextKey));
	return true;
}

bool switch_scene_changed(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	const bool has_scene = *obs_data_get_string(settings, kSwitchSceneKey) != '\0';
	obs_property_set_visible(obs_properties_get(props, kReturnSecondsKey), has_scene);
	return true;
}

bool save_replay_changed(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	obs_property_set_visible(obs_properties_get(props, kReplayDelayKey), obs_data_get_bool(settings, kSaveReplayKey));
	return true;
}

void add_scene_list(obs_properties_t *group)
{
	obs_property_t *list = obs_properties_add_list(group, kSwitchSceneKey, obs_module_text("GoalBar.Actions.SwitchScene"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_set_long_description(list, obs_module_text("GoalBar.Actions.SwitchSceneHint"));
	obs_property_list_add_string(list, obs_module_text("GoalBar.Actions.None"), "");
	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	for (size_t i = 0; i < scenes.sources.num; ++i) {
		const char *name = obs_source_get_name(scenes.sources.array[i]);
		if (name && *name)
			obs_property_list_add_string(list, name, name);
	}
	obs_frontend_source_list_free(&scenes);
	obs_property_set_modified_callback(list, switch_scene_changed);
}

void add_v2_properties(obs_properties_t *group)
{
	add_scene_list(group);
	obs_properties_add_int(group, kReturnSecondsKey, obs_module_text("GoalBar.Actions.ReturnSeconds"), 0, 600, 1);
	obs_property_t *replay = obs_properties_add_bool(group, kSaveReplayKey, obs_module_text("GoalBar.Actions.SaveReplay"));
	obs_property_set_long_description(replay, obs_module_text("GoalBar.Actions.SaveReplayHint"));
	obs_property_set_modified_callback(replay, save_replay_changed);
	obs_properties_add_int(group, kReplayDelayKey, obs_module_text("GoalBar.Actions.ReplayDelay"), 0, 30, 1);
	obs_property_t *shot = obs_properties_add_bool(group, kScreenshotKey, obs_module_text("GoalBar.Actions.Screenshot"));
	obs_property_set_long_description(shot, obs_module_text("GoalBar.Actions.ScreenshotHint"));
}

bool sound_changed(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	const bool has_sound = *obs_data_get_string(settings, kSoundKey) != '\0';
	obs_property_set_visible(obs_properties_get(props, kSoundVolumeKey), has_sound);
	obs_property_set_visible(obs_properties_get(props, kSoundMonitorKey), has_sound);
	return true;
}

// A sound file played by the Goal Bar itself: nothing to add to the scenes.
void add_sound_properties(obs_properties_t *group)
{
	obs_property_t *file = obs_properties_add_path(group, kSoundKey, obs_module_text("GoalBar.Actions.Sound"),
						       OBS_PATH_FILE, kSoundFilter, nullptr);
	obs_property_set_long_description(file, obs_module_text("GoalBar.Actions.SoundHint"));
	obs_property_set_modified_callback(file, sound_changed);
	obs_property_t *volume = obs_properties_add_int_slider(
		group, kSoundVolumeKey, obs_module_text("GoalBar.Actions.SoundVolume"), 0, 100, 5);
	obs_property_int_set_suffix(volume, " %");
	obs_property_t *monitor =
		obs_properties_add_bool(group, kSoundMonitorKey, obs_module_text("GoalBar.Actions.SoundMonitor"));
	obs_property_set_long_description(monitor, obs_module_text("GoalBar.Actions.SoundMonitorHint"));
}

void add_source_list(obs_properties_t *group, obs_source_t *owner)
{
	obs_property_t *list = obs_properties_add_list(group, kShowSourceKey, obs_module_text("GoalBar.Actions.ShowSource"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_set_long_description(list, obs_module_text("GoalBar.Actions.ShowSourceHint"));
	obs_property_list_add_string(list, obs_module_text("GoalBar.Actions.None"), "");
	SourceList sources{owner, {}};
	obs_enum_sources(collect_source_name, &sources);
	std::sort(sources.names.begin(), sources.names.end());
	for (const std::string &name : sources.names)
		obs_property_list_add_string(list, name.c_str(), name.c_str());
	obs_property_set_modified_callback(list, show_source_changed);
}

} // namespace

ActionSettings read_action_settings(obs_data_t *settings)
{
	ActionSettings out;
	out.celebrate = obs_data_get_bool(settings, kCelebrateKey);
	out.show_source = obs_data_get_string(settings, kShowSourceKey);
	out.show_seconds = static_cast<int>(std::clamp<long long>(obs_data_get_int(settings, kShowSecondsKey), 1, 120));
	out.auto_next = obs_data_get_bool(settings, kAutoNextKey);
	out.switch_scene = obs_data_get_string(settings, kSwitchSceneKey);
	out.return_seconds = static_cast<int>(std::clamp<long long>(obs_data_get_int(settings, kReturnSecondsKey), 0, 600));
	out.save_replay = obs_data_get_bool(settings, kSaveReplayKey);
	out.replay_delay = static_cast<int>(std::clamp<long long>(obs_data_get_int(settings, kReplayDelayKey), 0, 30));
	out.take_screenshot = obs_data_get_bool(settings, kScreenshotKey);
	out.sound.file = obs_data_get_string(settings, kSoundKey);
	out.sound.volume = static_cast<int>(std::clamp<long long>(obs_data_get_int(settings, kSoundVolumeKey), 0, 100));
	out.sound.monitor = obs_data_get_bool(settings, kSoundMonitorKey);
	return out;
}

void set_action_defaults(obs_data_t *settings)
{
	const ActionSettings defaults;
	obs_data_set_default_bool(settings, kCelebrateKey, defaults.celebrate);
	obs_data_set_default_string(settings, kShowSourceKey, defaults.show_source.c_str());
	obs_data_set_default_int(settings, kShowSecondsKey, defaults.show_seconds);
	obs_data_set_default_bool(settings, kAutoNextKey, defaults.auto_next);
	obs_data_set_default_string(settings, kSwitchSceneKey, defaults.switch_scene.c_str());
	obs_data_set_default_int(settings, kReturnSecondsKey, defaults.return_seconds);
	obs_data_set_default_bool(settings, kSaveReplayKey, defaults.save_replay);
	obs_data_set_default_int(settings, kReplayDelayKey, defaults.replay_delay);
	obs_data_set_default_bool(settings, kScreenshotKey, defaults.take_screenshot);
	obs_data_set_default_string(settings, kSoundKey, defaults.sound.file.c_str());
	obs_data_set_default_int(settings, kSoundVolumeKey, defaults.sound.volume);
	obs_data_set_default_bool(settings, kSoundMonitorKey, defaults.sound.monitor);
}

void add_action_properties(obs_properties_t *props, obs_source_t *owner, obs_property_clicked_t test_clicked,
			   void *data)
{
	obs_properties_t *group = obs_properties_create();
	obs_properties_add_bool(group, kCelebrateKey, obs_module_text("GoalBar.Actions.Celebrate"));
	add_source_list(group, owner);
	obs_properties_add_int(group, kShowSecondsKey, obs_module_text("GoalBar.Actions.ShowSeconds"), 1, 120, 1);
	add_sound_properties(group);
	obs_property_t *auto_next = obs_properties_add_bool(group, kAutoNextKey, obs_module_text("GoalBar.Actions.AutoNext"));
	obs_property_set_modified_callback(auto_next, auto_next_changed);
	obs_properties_add_int(group, settings_key::kStep, obs_module_text("GoalBar.Actions.Step"), 1, INT_MAX, 1);
	add_v2_properties(group);
	obs_property_t *test =
		obs_properties_add_button2(group, kTestKey, obs_module_text("GoalBar.Actions.Test"), test_clicked, data);
	obs_property_set_long_description(test, obs_module_text("GoalBar.Actions.TestHint"));
	obs_properties_add_group(props, kGroupKey, obs_module_text("GoalBar.Actions"), OBS_GROUP_NORMAL, group);
}

GoalActions::GoalActions(obs_source_t *owner)
	: owner_(owner),
	  frontend_(std::make_shared<FrontendState>()),
	  sound_(owner)
{
}

GoalActions::~GoalActions()
{
	std::lock_guard lock(mutex_);
	// Destroyed mid-celebration: hide the shown source, unless OBS is closing
	// (the UI task may never run, and the scenes are going away anyway).
	if (!obs_shutting_down()) {
		hide();
		return;
	}
	disconnect_media_signal();
	obs_weak_source_release(shown_);
	shown_ = nullptr;
}

void GoalActions::configure(const ActionSettings &settings)
{
	{
		std::lock_guard lock(mutex_);
		settings_ = settings;
	}
	sound_.configure(settings.sound);
}

void GoalActions::trigger(bool test)
{
	std::lock_guard lock(mutex_);
	ActionPlan plan;
	plan.celebrate = settings_.celebrate;
	plan.show_seconds = settings_.show_seconds;
	plan.auto_next = settings_.auto_next;

	obs_source_t *target = nullptr;
	if (!settings_.show_source.empty()) {
		target = obs_get_source_by_name(settings_.show_source.c_str());
		if (target == owner_) {
			obs_source_release(target);
			target = nullptr;
		}
		if (!target)
			obs_log(LOG_WARNING, "goal action: source '%s' not found", settings_.show_source.c_str());
	}
	plan.show_source = target != nullptr;
	plan.source_is_media = target && is_media_source(target);
	plan.source_loops = plan.source_is_media && media_loops(target);
	plan.switch_scene = !settings_.switch_scene.empty();
	plan.return_seconds = settings_.return_seconds;
	plan.save_replay = settings_.save_replay;
	plan.replay_delay = settings_.replay_delay;
	plan.take_screenshot = settings_.take_screenshot;

	++seed_;
	media_ended_ = false;
	sound_.play(); // a test run plays it too
	obs_log(LOG_INFO, "goal actions started%s", test ? " (test)" : "");
	for (const ActionCommand command : sequence_.start(plan, test))
		execute(command, target);
	obs_source_release(target);
}

GoalActions::Tick GoalActions::tick(float seconds)
{
	std::lock_guard lock(mutex_);
	if (sequence_.phase() == ActionPhase::Idle && !was_celebrating_ && !sequence_.has_pending())
		return {};

	std::vector<ActionCommand> commands;
	if (media_ended_.exchange(false))
		commands = sequence_.media_ended();
	for (const ActionCommand command : sequence_.tick(seconds))
		commands.push_back(command);

	Tick result;
	for (const ActionCommand command : commands) {
		if (command == ActionCommand::Advance) {
			result.advance = true;
			sequence_.advance_done(); // the caller advances right after this returns
		} else {
			execute(command, nullptr);
		}
	}

	const bool celebrating = sequence_.celebrating();
	if (celebrating)
		result.frame = celebration_frame(seed_, sequence_.elapsed());
	result.repaint = celebrating || was_celebrating_ || result.advance;
	was_celebrating_ = celebrating;
	return result;
}

// Caller holds mutex_. `target` is only needed for ShowSource.
void GoalActions::execute(ActionCommand command, obs_source_t *target)
{
	switch (command) {
	case ActionCommand::ShowSource:
		if (target)
			show(target);
		break;
	case ActionCommand::HideSource:
		hide();
		break;
	case ActionCommand::Advance:
		break; // done by the caller of tick()
	case ActionCommand::SwitchScene:
	case ActionCommand::ReturnScene:
	case ActionCommand::SaveReplay:
	case ActionCommand::TakeScreenshot:
		queue_frontend(command);
		break;
	}
}

// Caller holds mutex_. The scene name is copied into the task; the shared
// state is only touched by UI tasks, which run one after another.
void GoalActions::queue_frontend(ActionCommand command)
{
	if (obs_shutting_down())
		return;
	auto *task = new FrontendTask{frontend_, command, settings_.switch_scene};
	obs_queue_task(OBS_TASK_UI, run_frontend_task, task, false);
}

void GoalActions::show(obs_source_t *target)
{
	obs_weak_source_t *weak = obs_source_get_weak_source(target);
	if (shown_ && !obs_weak_source_references_source(shown_, target))
		hide(); // a different source is still up from an earlier run
	disconnect_media_signal();
	obs_weak_source_release(shown_);
	shown_ = weak;

	const bool media = is_media_source(target);
	if (media) {
		signal_handler_connect(obs_source_get_signal_handler(target), kMediaEndedSignal, on_media_ended, this);
		media_connected_ = true;
	}
	queue_visibility(shown_, true, media);
}

void GoalActions::hide()
{
	if (!shown_)
		return;
	disconnect_media_signal();
	queue_visibility(shown_, false, false);
	obs_weak_source_release(shown_);
	shown_ = nullptr;
}

// After this returns on_media_ended is not running and never runs again:
// libobs calls signal callbacks under the same lock disconnect takes.
void GoalActions::disconnect_media_signal()
{
	if (!media_connected_)
		return;
	media_connected_ = false;
	if (obs_source_t *source = obs_weak_source_get_source(shown_)) {
		signal_handler_disconnect(obs_source_get_signal_handler(source), kMediaEndedSignal, on_media_ended,
					  this);
		obs_source_release(source);
	}
}

void GoalActions::on_media_ended(void *data, calldata_t *)
{
	static_cast<GoalActions *>(data)->media_ended_ = true;
}

} // namespace goalbar::obs
