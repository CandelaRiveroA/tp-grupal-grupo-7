#pragma once

#include "world/ConfigLoader.h"
#include "world/HudOverlayCatalog.h"
#include "world/HudOverlayTomlReader.h"

namespace world {

// Carga ui/hud.toml hacia un HudOverlayCatalog. Mismo patrón que
// DigitConfigLoader / CursorConfigLoader: TomlDocument -> reader interno
// -> datos puros. Lanza ConfigError si el archivo es inválido.
using HudOverlayConfigLoader = ConfigLoader<HudOverlayTomlReader>;

}  // namespace world
