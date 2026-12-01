#include "sdl/render/SpriteDrawer.h"

#include <SDL2pp/SDL2pp.hh>

#include "core/Constants.h"
#include "sdl/render/SheetCache.h"
#include "sdl/render/SpriteSheet.h"

namespace sdl {

SpriteDrawer::SpriteDrawer(SheetCache& sheets): sheets_(sheets) {}

void SpriteDrawer::draw(const world::SpriteVisual& visual, const world::PixelBox& box) {
    drawRegion(
            visual.sheetImage, world::PixelSize{visual.cellWidth, visual.cellHeight},
            world::SheetRegion(world::SheetCell(visual.col, visual.row), visual.cols, visual.rows),
            box);
}

void SpriteDrawer::drawFitted(const world::SpriteVisual& visual, const world::PixelBox& box) {
    draw(visual, visual.fitIn(box));
}

void SpriteDrawer::drawRegion(const std::string& sheet, const world::PixelSize& cell,
                              const world::SheetRegion& region, const world::PixelBox& box) {
    sheets_.sheetOf(sheet, cell.width, cell.height)
            .drawBlock(region.at.col, region.at.row, region.cols, region.rows,
                       SDL2pp::Rect(box.x, box.y, box.width, box.height));
}

}  // namespace sdl
