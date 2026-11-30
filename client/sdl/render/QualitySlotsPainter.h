#pragma once

#include "world/Color.h"
#include "world/CropQuality.h"
#include "world/PixelBox.h"

namespace world {
struct CropDefinition;
}

namespace sdl {

class PagedModalPainter;
class SpriteDrawer;

struct QualitySlotLook {
    world::Color fill{};
    world::Color border{};
    int borderPx = 0;
};

class QualitySlotsPainter {
public:
    QualitySlotsPainter(const PagedModalPainter& boxes, SpriteDrawer& sprites);

    void drawSlot(const world::CropDefinition& crop, world::CropQuality quality,
                  const world::PixelBox& slot, const world::PixelBox& sprite,
                  const QualitySlotLook& look);

private:
    const PagedModalPainter& boxes_;
    SpriteDrawer& sprites_;
};

}  // namespace sdl
