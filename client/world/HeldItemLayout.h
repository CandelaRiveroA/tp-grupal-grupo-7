#pragma once

#include "world/CharacterLayout.h"
#include "world/ScenePixelMapper.h"

namespace world {

class HeldItemLayout {
public:
    HeldItemLayout(const PixelRect& bodyBox, int drawnWidth, int drawnHeight, int itemWidth,
                   int itemHeight, int offsetY);

    PixelRect rect() const;

private:
    CharacterLayout body_;
    int itemWidth_;
    int itemHeight_;
    int offsetY_;
};

}  // namespace world
