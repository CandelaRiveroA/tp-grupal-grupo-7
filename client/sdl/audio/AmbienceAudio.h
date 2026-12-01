#pragma once

#include <string>

#include "core/AmbienceMusic.h"
#include "game/AmbienceOutput.h"
#include "sdl/audio/AudioPlayer.h"

namespace sdl {

class AmbienceAudio: public game::AmbienceOutput {
public:
    AmbienceAudio(core::AmbienceMusic& music, AudioPlayer& effects);

    void playMusic(const std::string& file) override;
    void stopMusic() override;
    void startOverlay(const std::string& file) override;
    void stopOverlay(const std::string& file) override;

private:
    core::AmbienceMusic& music_;
    AudioPlayer& effects_;
};

}  // namespace sdl
