#pragma once

#include "world/ConfigError.h"
#include "world/ConfigLoader.h"
#include "world/OverlayTomlReader.h"
#include "world/WorldOverlay.h"

namespace world {

using OverlayLoader = ConfigLoader<OverlayTomlReader>;

}  // namespace world
