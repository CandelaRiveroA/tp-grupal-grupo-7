#pragma once

#include <map>
#include <optional>
#include <string>

#include "world/SoundCategory.h"

namespace world {

// Vocabulario compartido de las categorías de audio en los TOML ("sfx",
// "music"): UNA sola tabla para que settings.toml y sounds.toml hablen el
// mismo idioma. Sumar una categoría = una fila acá (y su valor en
// SoundCategory).
class SoundCategoryNames {
public:
    SoundCategoryNames();

    std::optional<SoundCategory> find(const std::string& name) const;

private:
    std::map<std::string, SoundCategory> names_;
};

}  // namespace world
