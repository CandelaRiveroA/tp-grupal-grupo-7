#pragma once

#include "world/ConfigLoader.h"
#include "world/GroundCatalog.h"
#include "world/GroundTomlReader.h"

namespace world {

// Carga ground.toml hacia un GroundCatalog.
// Mismo patrón que CropConfigLoader / ResourceConfigLoader:
// TomlDocument -> reader interno (clase propia) -> datos puros.
// Lanza ConfigError si el archivo es inválido.
using GroundConfigLoader = ConfigLoader<GroundTomlReader>;

}  // namespace world
