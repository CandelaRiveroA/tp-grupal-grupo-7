#pragma once

#include "world/ConfigLoader.h"
#include "world/DigitCatalog.h"
#include "world/DigitTomlReader.h"

namespace world {

// Carga digits.toml hacia un DigitCatalog. Mismo patrón que
// ResourceConfigLoader / InventoryConfigLoader: TomlDocument -> reader
// interno -> datos puros. Lanza ConfigError si el archivo es inválido.
using DigitConfigLoader = ConfigLoader<DigitTomlReader>;

}  // namespace world
