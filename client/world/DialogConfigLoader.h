#pragma once

#include "world/ConfigLoader.h"
#include "world/DialogCatalog.h"
#include "world/DialogTomlReader.h"

namespace world {

// Carga ui/dialogs.toml hacia un DialogCatalog. Mismo patrón que
// CursorConfigLoader / ResourceConfigLoader: TomlDocument -> reader
// interno -> datos puros. Lanza ConfigError si el archivo es inválido.
using DialogConfigLoader = ConfigLoader<DialogTomlReader>;

}  // namespace world
