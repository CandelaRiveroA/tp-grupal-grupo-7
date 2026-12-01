#pragma once

#include <string>

namespace core {

class AmbienceMusic {
public:
    virtual ~AmbienceMusic() = default;

    virtual void playFile(const std::string& file) = 0;

    virtual void stop() = 0;
};

}  // namespace core
