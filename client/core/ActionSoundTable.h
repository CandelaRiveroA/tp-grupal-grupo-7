#pragma once

#include <map>
#include <utility>

#include "sdl/audio/AudioCatalog.h"
#include "world/CharacterAppearance.h"
#include "world/CreatureCatalog.h"

namespace core {

// Cuándo suena el sonido de una acción (vocabulario de presentación,
// convención §4). `Start` = al empezar la acción (el caso histórico);
// `LastFrame` = recién al entrar al ÚLTIMO cuadro de la animación (el
// hechizo del vampiro suena con el gesto final, no con el arranque).
enum class ActionSoundMoment {
    Start,
    LastFrame,
};

// Fila de la tabla de sonidos por acción.
struct ActionSound {
    sdl::SoundId sound;
    ActionSoundMoment moment;
};

// Qué suena al empezar cada acción de cada criatura, tal como lo declara
// audio/actions.toml. Un par (criatura, acción) sin fila no suena.
struct ActionSoundTable {
    std::map<std::pair<world::CreatureKind, world::ActionKind>, ActionSound> sounds;
};

}  // namespace core
