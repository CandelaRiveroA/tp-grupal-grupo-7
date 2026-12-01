#pragma once

#include <vector>

#include "core/ObtainedSounds.h"
#include "game/LocalWorldView.h"
#include "game/ValueChangeCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "world/ObtainedSoundCatalog.h"

namespace core {

class SessionSounds {
public:
    explicit SessionSounds(const world::ObtainedSoundCatalog& obtained);

    std::vector<sdl::SoundId> soundsFor(const game::LocalWorldView& state);

private:
    bool receivedGift(const game::LocalWorldView& state) const;

    game::ValueChangeCue chat_;
    game::ValueChangeCue gold_;
    ObtainedSounds obtained_;
};

}  // namespace core
