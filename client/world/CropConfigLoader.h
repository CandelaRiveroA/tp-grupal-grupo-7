#pragma once

#include "world/ConfigLoader.h"
#include "world/CropCatalog.h"
#include "world/CropTomlReader.h"

namespace world {

// Carga crops.toml hacia un CropCatalog.
// Mismo patrón que ResourceConfigLoader / InventoryConfigLoader:
// TomlDocument -> reader interno (clase propia) -> datos puros.
// Lanza ConfigError si el archivo es inválido.
using CropConfigLoader = ConfigLoader<CropTomlReader>;

}  // namespace world
