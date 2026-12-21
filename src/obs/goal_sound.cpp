#include "obs/goal_sound.hpp"

#include "obs/obs_shutdown.hpp"

#include <obs-module.h>
#include <plugin-support.h>

#include <algorithm>
#include <cstring>
#include <mutex>
#include <utility>

namespace goalbar::obs {

struct GoalSound::State {
	std::mutex mutex;
	obs_weak_source_t *owner = nullptr; // for the UI tasks
	SoundSettings settings;
	obs_source_t *media = nullptr; // the child, owned; only swapped under mutex
	std::string media_file;        // the file `media` plays
	bool closed = false;
};

namespace {

obs_source_t *create_media(const std::string &file)
{
	obs_data_t *settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", file.c_str());
	obs_data_set_bool(settings, "looping", false);
	// Starts playing right away: it is only created when the goal is reached.
	obs_data_set_bool(settings, "restart_on_activate", false);
	obs_data_set_bool(settings, "close_when_inactive", false);
	obs_data_set_bool(settings, "clear_on_media_end", true);
	obs_data_set_bool(settings, "hw_decode", false);
	obs_source_t *media = obs_source_create_private("ffmpeg_source", "Goal Bar sound", settings);
	obs_data_release(settings);
	return media;
}

void apply_levels(obs_source_t *media, const SoundSettings &settings)
{
	obs_source_set_volume(media, float(std::clamp(settings.volume, 0, 100)) / 100.0f);
#if LIBOBS_API_MAJOR_VER >= 33
	// "Monitor and output": heard on the monitoring device and still sent to the Goal Bar.
	obs_source_set_monitoring_enabled(media, settings.monitor);
#else
	obs_source_set_monitoring_type(media, settings.monitor ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT
							       : OBS_MONITORING_TYPE_NONE);
#endif
}

// Takes the media source out of the Goal Bar and releases it. Never under the mutex.
void drop_media(obs_source_t *owner, obs_source_t *media)
{
	if (!media)
		return;
	if (owner)
		obs_source_remove_active_child(owner, media);
	obs_source_release(media);
}

struct PlayTask {
	std::shared_ptr<GoalSound::State> state;
	bool play = false; // false: only apply a settings change
};

// UI thread.
void run_task(void *param)
{
	std::unique_ptr<PlayTask> task(static_cast<PlayTask *>(param));
	GoalSound::State &state = *task->state;

	SoundSettings settings;
	obs_source_t *current = nullptr;
	std::string current_file;
	obs_source_t *owner = nullptr;
	{
		std::lock_guard lock(state.mutex);
		if (state.closed)
			return;
		settings = state.settings;
		current = obs_source_get_ref(state.media);
		current_file = state.media_file;
		owner = obs_weak_source_get_source(state.owner);
	}
	if (!owner) {
		obs_source_release(current);
		return;
	}

	// A settings change: new levels for the same file, or drop a player whose
	// file changed (a new one is created when the sound plays).
	if (!task->play && current && current_file == settings.file) {
		apply_levels(current, settings);
		obs_source_release(current);
		obs_source_release(owner);
		return;
	}
	obs_source_release(current);

	// Each play gets a new player: restarting one that already ended makes
	// libobs drop its audio as lagging (its timestamps restart in the past).
	obs_source_t *media = nullptr;
	if (task->play && !settings.file.empty()) {
		media = create_media(settings.file);
		if (media) {
			apply_levels(media, settings);
			obs_source_add_active_child(owner, media);
		} else {
			obs_log(LOG_WARNING, "goal sound: could not open %s", settings.file.c_str());
		}
	}
	obs_source_t *old = nullptr;
	{
		std::lock_guard lock(state.mutex);
		if (!state.closed && (media || settings.file != state.media_file)) {
			old = state.media;
			state.media = media;
			state.media_file = media ? settings.file : std::string();
			media = nullptr;
		}
	}
	drop_media(owner, old);
	drop_media(owner, media); // closed meanwhile
	obs_source_release(owner);
}

void queue(const std::shared_ptr<GoalSound::State> &state, bool play)
{
	if (obs_shutting_down())
		return;
	obs_queue_task(OBS_TASK_UI, run_task, new PlayTask{state, play}, false);
}

} // namespace

GoalSound::GoalSound(obs_source_t *owner) : owner_(owner), state_(std::make_shared<State>())
{
	state_->owner = obs_source_get_weak_source(owner);
}

GoalSound::~GoalSound()
{
	obs_source_t *media = nullptr;
	{
		std::lock_guard lock(state_->mutex);
		state_->closed = true;
		media = state_->media;
		state_->media = nullptr;
		obs_weak_source_release(state_->owner);
		state_->owner = nullptr;
	}
	drop_media(owner_, media); // the owner is still valid while it is being destroyed
}

void GoalSound::configure(const SoundSettings &settings)
{
	bool changed = false;
	bool had_media = false;
	{
		std::lock_guard lock(state_->mutex);
		changed = !(state_->settings == settings);
		state_->settings = settings;
		had_media = state_->media != nullptr;
	}
	if (changed && had_media)
		queue(state_, false);
}

void GoalSound::play()
{
	{
		std::lock_guard lock(state_->mutex);
		if (state_->settings.file.empty())
			return;
	}
	queue(state_, true);
}

bool GoalSound::render_audio(uint64_t *ts_out, obs_source_audio_mix *audio_output, uint32_t mixers,
			     size_t channels)
{
	std::lock_guard lock(state_->mutex);
	obs_source_t *media = state_->media;
	if (!media || obs_source_audio_pending(media))
		return false;
	const uint64_t timestamp = obs_source_get_audio_timestamp(media);
	if (!timestamp)
		return false;
	obs_source_audio_mix mix;
	obs_source_get_audio_mix(media, &mix);
	for (size_t output = 0; output < MAX_AUDIO_MIXES; ++output) {
		if ((mixers & (1u << output)) == 0)
			continue;
		for (size_t channel = 0; channel < channels; ++channel)
			std::memcpy(audio_output->output[output].data[channel], mix.output[output].data[channel],
				    AUDIO_OUTPUT_FRAMES * sizeof(float));
	}
	*ts_out = timestamp;
	return true;
}

void GoalSound::enum_active(obs_source_enum_proc_t callback, void *param)
{
	std::lock_guard lock(state_->mutex);
	if (state_->media)
		callback(owner_, state_->media, param);
}

} // namespace goalbar::obs
