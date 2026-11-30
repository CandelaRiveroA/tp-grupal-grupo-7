#pragma once

#include "world/ObtainedBannerCatalog.h"
#include "world/ConfigLoader.h"
#include "world/ObtainedBannerTomlReader.h"

namespace world {

// Carga obtained_banner.toml hacia un ObtainedBannerCatalog. Misma forma
// que ResourceConfigLoader: desde archivo o desde string, traduciendo
// TomlError a ConfigError.
using ObtainedBannerConfigLoader = ConfigLoader<ObtainedBannerTomlReader>;

}  // namespace world
