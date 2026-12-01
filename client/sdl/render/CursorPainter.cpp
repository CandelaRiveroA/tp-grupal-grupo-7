#include "sdl/render/CursorPainter.h"

#include <SDL2pp/SDL2pp.hh>

#include "sdl/context/SdlContext.h"

namespace sdl {

CursorPainter::CursorPainter(SdlContext& context): sheets_(context) {}

void CursorPainter::draw(const world::CursorCatalog& catalog, const world::CursorKind kind,
                         const game::PointerPosition& position) {
    const world::SpriteVisual* visual = catalog.find(kind);
    if (visual == nullptr) {
        return;
    }

    const world::PixelBox box =
            catalog.drawBoxAt(*visual, world::PixelPoint{position.x, position.y});
    SpriteSheet& sheet = sheets_.sheetOf(visual->sheetImage, visual->cellWidth, visual->cellHeight);
    sheet.draw(visual->col, visual->row, SDL2pp::Rect(box.x, box.y, box.width, box.height));
}

}  // namespace sdl
