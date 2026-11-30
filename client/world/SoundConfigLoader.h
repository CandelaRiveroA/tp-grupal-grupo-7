#pragma once

#include "world/ConfigLoader.h"
#include "world/SoundFileCatalog.h"
#include "world/SoundTomlReader.h"

namespace world {

// Carga audio/sounds.toml hacia un SoundFileCatalog.
using SoundConfigLoader = ConfigLoader<SoundTomlReader>;

}  // namespace world
