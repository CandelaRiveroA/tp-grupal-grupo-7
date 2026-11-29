#pragma once

#include "sdl/render/SpriteDrawer.h"
#include "world/NpcCatalog.h"
#include "world/PixelBox.h"

namespace sdl {
class InventoryHud;
class SdlContext;
class TextRenderer;
}

namespace sdl {

class NpcPopupPainter {
public:
	NpcPopupPainter(SdlContext& context, InventoryHud& inventoryHud,
			TextRenderer& text, SheetCache& sheets);

	void draw(const world::NpcDef& npc, int screenW, int screenH);

private:
	void drawPortrait(const world::NpcPortrait& portrait,
			  const world::PixelBox& box);

	SdlContext& context_;
	InventoryHud& inventoryHud_;
	TextRenderer& text_;
	SpriteDrawer sprites_;
};

}
