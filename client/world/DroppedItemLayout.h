#pragma once

#include "world/ScenePixelMapper.h"
#include "world/SpriteVisual.h"

namespace world {

class DroppedItemLayout {
public:
    world::PixelRect rectFor(const world::PixelRect& cellRect,
                             const world::SpriteVisual& visual) const;
};

}  // namespace world
