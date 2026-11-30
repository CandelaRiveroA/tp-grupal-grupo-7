#pragma once

#include "world/ResourceCatalog.h"
#include "world/ConfigLoader.h"
#include "world/ResourceTomlReader.h"

namespace world {

// Carga resources.toml hacia un ResourceCatalog.
// Mismo patrón que InventoryConfigLoader / ToolOverlayLoader:
// TomlDocument -> reader interno (clase propia) -> datos puros.
// Lanza ConfigError si el archivo es inválido.
using ResourceConfigLoader = ConfigLoader<ResourceTomlReader>;

}  // namespace world
