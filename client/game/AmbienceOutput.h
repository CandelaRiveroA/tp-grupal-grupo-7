#pragma once

#include <string>

namespace game {

class AmbienceOutput {
public:
    virtual ~AmbienceOutput() = default;

    virtual void playMusic(const std::string& file) = 0;
    virtual void stopMusic() = 0;

    virtual void startOverlay(const std::string& file) = 0;
    virtual void stopOverlay(const std::string& file) = 0;
};

}  // namespace game
