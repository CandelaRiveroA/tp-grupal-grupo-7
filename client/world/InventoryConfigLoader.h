#pragma once

#include "world/ConfigError.h"
#include "world/InventoryLayout.h"
#include "world/ConfigLoader.h"
#include "world/InventoryTomlReader.h"

namespace world {

using InventoryConfigLoader = ConfigLoader<InventoryTomlReader>;

}  // namespace world
