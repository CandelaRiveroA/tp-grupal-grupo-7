#pragma once

#include <SDL2/SDL_mixer.h>

#include <map>
#include <string>

#include "core/AmbienceMusic.h"
#include "core/MusicControl.h"
#include "core/MusicTrack.h"
#include "sdl/log/Logger.h"

namespace sdl {

class MusicPlayer : public core::MusicControl, public core::AmbienceMusic {
public:
	MusicPlayer();
	~MusicPlayer() override;

	MusicPlayer(const MusicPlayer&) = delete;
	MusicPlayer& operator=(const MusicPlayer&) = delete;

	void play(core::MusicTrack track) override;
	void playFile(const std::string& file) override;
	void stop() override;

private:
	void start(Mix_Music* music);

	std::map<core::MusicTrack, Mix_Music*> tracks_;
	std::map<std::string, Mix_Music*> files_;
	Mix_Music* current_;
	bool opened_;
	Logger logger_;
};

}
