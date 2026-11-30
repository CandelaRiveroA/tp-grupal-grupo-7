#pragma once

#include "world/ConfigLoader.h"
#include "world/DayStageTomlReader.h"

namespace world {

// Carga las etapas del día de ui/lighting.toml hacia una DayStageTable.
using DayStageConfigLoader = ConfigLoader<DayStageTomlReader>;

}  // namespace world
