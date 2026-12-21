// OBS adapter: the sound played when the goal is reached. A private media
// source (ffmpeg_source) is the Goal Bar's own child: its audio comes out
// through the Goal Bar (stream and recording) and, optionally, the audio
// monitoring, with nothing to add to the scenes.
//
// Threads: configure() and play() from any thread; the media source is
// created and restarted on the UI thread. render_audio() and enum_active() run
// on the audio thread and never wait for anything but this object's mutex,
// which no other thread holds while calling into libobs.
#pragma once

#include <obs.h>

#include <memory>
#include <string>

namespace goalbar::obs {

struct SoundSettings {
	std::string file; // empty: no sound
	int volume = 100; // percent
	bool monitor = true; // also play it on the audio monitoring device

	bool operator==(const SoundSettings &o) const
	{
		return file == o.file && volume == o.volume && monitor == o.monitor;
	}
};

class GoalSound {
public:
	explicit GoalSound(obs_source_t *owner);
	// The owner is being destroyed: drops the media source.
	~GoalSound();

	GoalSound(const GoalSound &) = delete;
	GoalSound &operator=(const GoalSound &) = delete;

	void configure(const SoundSettings &settings);
	// Plays the sound from the start (restarts it when already playing).
	void play();

	// The owner's audio_render: the sound's audio, when it is playing.
	bool render_audio(uint64_t *ts_out, obs_source_audio_mix *audio_output, uint32_t mixers, size_t channels);
	// The owner's enum_active_sources: the media source, so libobs renders its audio.
	void enum_active(obs_source_enum_proc_t callback, void *param);

	struct State; // shared with queued UI tasks

private:
	obs_source_t *const owner_;
	std::shared_ptr<State> state_;
};

} // namespace goalbar::obs
