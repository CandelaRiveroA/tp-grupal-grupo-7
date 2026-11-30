#pragma once

#include "world/BuildPlaceCatalog.h"
#include "world/ConfigLoader.h"
#include "world/BuildPlaceTomlReader.h"

namespace world {

// Carga buildplace.toml hacia un BuildPlaceCatalog.
// Mismo patrón que GroundConfigLoader / CropConfigLoader.
// Lanza ConfigError si el archivo es inválido.
using BuildPlaceConfigLoader = ConfigLoader<BuildPlaceTomlReader>;

}  // namespace world
