#pragma once

#include "world/ToolOverlay.h"
#include "world/ConfigLoader.h"
#include "world/ToolOverlayTomlReader.h"

namespace world {

// Carga tools_overlay.toml hacia un ToolOverlayCatalog.
// Mismo patrón que CharacterCatalogLoader / InventoryConfigLoader:
// TomlDocument -> reader interno -> structs de datos puros.
// Lanza ConfigError si el archivo es inválido.
using ToolOverlayLoader = ConfigLoader<ToolOverlayTomlReader>;

}  // namespace world
