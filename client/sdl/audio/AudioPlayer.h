#pragma once

#include <SDL2/SDL_mixer.h>

#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "game/SoundCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "sdl/log/Logger.h"

namespace sdl {

class AudioPlayer {
public:
	AudioPlayer();
	~AudioPlayer();

	AudioPlayer(const AudioPlayer&) = delete;
	AudioPlayer& operator=(const AudioPlayer&) = delete;

	void play(SoundId id);

	void playCue(game::CueKind cue);

	void playLoop(const std::string& file);

	void stopLoop(const std::string& file);

private:
	SoundCatalog sounds_;

	std::array<Mix_Chunk*, kSoundCount> chunks_;

	std::vector<std::pair<game::CueKind, SoundId>> cueSounds_;

	std::map<std::string, Mix_Chunk*> loopChunks_;
	std::map<std::string, int> loopChannels_;
	Logger logger_;
};

}
