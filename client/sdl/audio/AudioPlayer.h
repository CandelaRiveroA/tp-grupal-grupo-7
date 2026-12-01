#pragma once

#include <array>
#include <map>
#include <string>

#include <SDL2/SDL_mixer.h>

#include "game/SoundCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "sdl/audio/MixResources.h"
#include "sdl/audio/MixerDevice.h"
#include "sdl/log/Logger.h"

namespace sdl {

class AudioPlayer {
public:
    explicit AudioPlayer(const SoundCatalog& sounds);

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;

    void play(SoundId id);

    void stop(SoundId id);

    void playCue(game::CueKind cue);

    void playLoop(const std::string& file);

    void stopLoop(const std::string& file);

private:
    void loadEffects();

    MixerDevice device_;
    SoundCatalog sounds_;

    std::array<ChunkPtr, kSoundCount> chunks_;

    std::array<int, kSoundCount> channels_;

    std::map<game::CueKind, SoundId> cueSounds_;

    std::map<std::string, ChunkPtr> loopChunks_;
    std::map<std::string, int> loopChannels_;
    Logger logger_;
};

}  // namespace sdl
