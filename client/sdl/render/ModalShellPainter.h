#pragma once

#include <SDL2pp/SDL2pp.hh>

#include "world/Color.h"
#include "world/PagedModal.h"
#include "world/PixelBox.h"

namespace sdl {

class InventoryHud;
class SdlContext;

// Dibuja la carcasa común de los modales centrados (fondo oscurecido,
// pergamino cálido, marco de madera 9-slice, cajas con borde y texturas).
// Compartido entre PagedModalPainter y VictoryPopupPainter.
class ModalShellPainter {
public:
	ModalShellPainter(SdlContext& context, InventoryHud& inventoryHud,
			  const world::ModalShellSpec& spec);

	void drawShell(const world::ModalShellLayout& layout, int screenW,
		       int screenH);
	void fillRect(const world::PixelBox& box,
		      const world::Color& color) const;
	void drawBorderedBox(const world::PixelBox& box,
			     const world::Color& fill,
			     const world::Color& border, int borderPx) const;
	void drawTexture(SDL2pp::Texture& texture,
			 const world::PixelBox& box) const;

private:
	SDL2pp::Rect toSdlRect(const world::PixelBox& box) const;
	SDL2pp::Color toSdlColor(const world::Color& color) const;

	SdlContext& context_;
	InventoryHud& inventoryHud_;
	world::ModalShellSpec spec_;
};

}  // namespace sdl
