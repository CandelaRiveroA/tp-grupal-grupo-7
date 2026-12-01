#pragma once

#include <optional>
#include <string>

#include "sdl/audio/AudioCatalog.h"
#include "sdl/audio/SoundIdNames.h"
#include "world/ObtainedSoundCatalog.h"

namespace core {

class ObtainedSounds {
public:
    explicit ObtainedSounds(const world::ObtainedSoundCatalog& catalog);

    std::optional<sdl::SoundId> soundFor(const std::string& contentId) const;

private:
    void requireKnownNames() const;

    const world::ObtainedSoundCatalog& catalog_;
    sdl::SoundIdNames names_;
};

}  // namespace core
