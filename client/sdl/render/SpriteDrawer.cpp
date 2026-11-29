#include "sdl/render/SpriteDrawer.h"

#include <SDL2pp/SDL2pp.hh>

#include "core/Constants.h"
#include "sdl/render/SheetCache.h"
#include "sdl/render/SpriteSheet.h"

namespace sdl {

SpriteDrawer::SpriteDrawer(SheetCache& sheets) : sheets_(sheets) {}

void SpriteDrawer::draw(const world::SpriteVisual& visual, const world::PixelBox& box) {
	sheets_.sheet(visual.sheetImage, core::assetPath(visual.sheetImage),
		      visual.cellWidth, visual.cellHeight)
		.drawBlock(visual.col, visual.row, visual.cols, visual.rows,
			   SDL2pp::Rect(box.x, box.y, box.width, box.height));
}

void SpriteDrawer::drawFitted(const world::SpriteVisual& visual,
			      const world::PixelBox& box) {
	draw(visual, visual.fitIn(box));
}

}
