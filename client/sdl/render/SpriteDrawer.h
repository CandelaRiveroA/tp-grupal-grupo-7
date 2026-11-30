#pragma once

#include <string>

#include "world/PixelBox.h"
#include "world/SpriteVisual.h"

namespace sdl {

class SheetCache;

class SpriteDrawer {
public:
    explicit SpriteDrawer(SheetCache& sheets);

    void draw(const world::SpriteVisual& visual, const world::PixelBox& box);
    void drawFitted(const world::SpriteVisual& visual, const world::PixelBox& box);
    void drawRegion(const std::string& sheet, const world::PixelSize& cell,
                    const world::SheetRegion& region, const world::PixelBox& box);

private:
    SheetCache& sheets_;
};

}  // namespace sdl
