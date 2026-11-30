#pragma once

#include "core/ActionSoundTomlReader.h"
#include "world/ConfigLoader.h"

namespace core {

// Carga audio/actions.toml hacia una ActionSoundTable.
using ActionSoundConfigLoader = world::ConfigLoader<ActionSoundTomlReader>;

}  // namespace core
