#pragma once

#include "world/CursorCatalog.h"
#include "world/ConfigLoader.h"
#include "world/CursorTomlReader.h"

namespace world {

// Carga ui/cursors.toml hacia un CursorCatalog. Mismo patrón que
// DigitConfigLoader / ResourceConfigLoader: TomlDocument -> reader
// interno -> datos puros. Lanza ConfigError si el archivo es inválido.
using CursorConfigLoader = ConfigLoader<CursorTomlReader>;

}  // namespace world
