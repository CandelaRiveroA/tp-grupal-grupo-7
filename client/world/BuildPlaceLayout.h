#pragma once

#include "world/BuildPlaceCatalog.h"
#include "world/ScenePixelMapper.h"

namespace world {

class BuildPlaceLayout {
public:
    world::PixelRect rectFor(const world::PixelRect& cellRect,
                             const world::BuildPlaceVisual& visual) const;
};

}  // namespace world
