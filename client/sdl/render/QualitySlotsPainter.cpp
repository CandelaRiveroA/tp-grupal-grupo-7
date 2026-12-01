#include "sdl/render/QualitySlotsPainter.h"

#include "sdl/render/PagedModalPainter.h"
#include "sdl/render/SpriteDrawer.h"
#include "world/CropCatalog.h"

namespace sdl {

QualitySlotsPainter::QualitySlotsPainter(const PagedModalPainter& boxes, SpriteDrawer& sprites):
        boxes_(boxes), sprites_(sprites) {}

void QualitySlotsPainter::drawSlot(const world::CropDefinition& crop,
                                   const world::CropQuality quality, const world::PixelBox& slot,
                                   const world::PixelBox& sprite, const QualitySlotLook& look) {
    boxes_.drawBorderedBox(slot, look.fill, look.border, look.borderPx);
    if (const world::SpriteVisual* visual = crop.spriteForStage(crop.finalStage(), quality)) {
        sprites_.drawFitted(*visual, sprite);
    }
}

}  // namespace sdl
