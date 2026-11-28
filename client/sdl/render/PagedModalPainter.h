#pragma once

#include <SDL2pp/SDL2pp.hh>

#include <optional>
#include <string>

#include "sdl/render/ModalShellPainter.h"
#include "world/Color.h"
#include "world/PagedModal.h"
#include "world/PixelBox.h"

namespace sdl {

class InventoryHud;
class SdlContext;
class TextRenderer;

// Dibuja la carcasa común y las flechas laterales de los modales paginados
// (WorldMapPainter y CommunityPopupPainter), componiendo ModalShellPainter.
class PagedModalPainter {
public:
	PagedModalPainter(SdlContext& context, InventoryHud& inventoryHud,
			  TextRenderer& text, const world::PagedModalSpec& spec);

	void drawShell(const world::ModalShellLayout& layout, int screenW,
		       int screenH);
	void drawArrows(const world::PagedModalLayout& layout);
	void fillRect(const world::PixelBox& box,
		      const world::Color& color) const;
	void drawBorderedBox(const world::PixelBox& box,
			     const world::Color& fill,
			     const world::Color& border, int borderPx) const;
	void drawTexture(SDL2pp::Texture& texture,
			 const world::PixelBox& box) const;

private:
	void drawArrow(std::optional<SDL2pp::Texture>& texture,
		       const std::string& fallbackText,
		       const world::PixelBox& box);

	TextRenderer& text_;
	world::PagedModalSpec spec_;
	ModalShellPainter shell_;
	std::optional<SDL2pp::Texture> leftArrowTex_;
	std::optional<SDL2pp::Texture> rightArrowTex_;
};

}  // namespace sdl
