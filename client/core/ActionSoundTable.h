#pragma once

#include <map>
#include <utility>

#include "sdl/audio/AudioCatalog.h"
#include "world/CharacterAppearance.h"
#include "world/CreatureCatalog.h"

namespace core {

enum class ActionSoundMoment {
    Start,
    LastFrame,
};

struct ActionSound {
    sdl::SoundId sound;
    ActionSoundMoment moment;
};

struct ActionSoundTable {
    std::map<std::pair<world::CreatureKind, world::ActionKind>, ActionSound> sounds;
};

}  // namespace core
