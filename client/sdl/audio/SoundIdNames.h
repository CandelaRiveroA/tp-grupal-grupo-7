#pragma once

#include <map>
#include <optional>
#include <string>

#include "sdl/audio/AudioCatalog.h"

namespace sdl {

// Vocabulario compartido de los sonidos en los TOML ("step", "enemy_hit",
// ...): UNA sola tabla nombre -> SoundId para sounds.toml, actions.toml y
// obtained.toml. Sumar un sonido = un valor en SoundId, una fila acá y su
// [[sound]] en audio/sounds.toml.
class SoundIdNames {
public:
    SoundIdNames();

    std::optional<SoundId> find(const std::string& name) const;
    const std::map<std::string, SoundId>& entries() const;

private:
    std::map<std::string, SoundId> names_;
};

}  // namespace sdl
