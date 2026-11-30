#pragma once

#include <map>

#include "core/modal/ModalPopup.h"
#include "game/MarketPopupState.h"
#include "sdl/render/MarketPopupPainter.h"
#include "world/MarketPopupLayout.h"

namespace sdl {
class InventoryHud;
class SdlContext;
class SheetCache;
class TextRenderer;
}
namespace world {
class ContentCatalog;
class CropCatalog;
class MarketCatalog;
}

namespace core {

// El catálogo de un comerciante: estado, páginas y dibujo juntos.
class MarketModal : public ModalPopup {
public:
	MarketModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
		    sdl::TextRenderer& text, sdl::SheetCache& sheets,
		    const world::ContentCatalog& content, const world::CropCatalog& crops,
		    const world::MarketCatalog& catalog);

	// Abre la oferta; si ya está abierta la del mismo comerciante no hace
	// nada, si es de otro la reemplaza.
	void open(const world::MarketOffer& offer);

	bool isOpen() const override;
	void close() override;
	void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
	bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
	void draw(const ModalFrame& frame) override;

private:
	world::MarketControl controlAt(const world::PixelPoint& point) const;
	void prevPage();
	void nextPage();

	sdl::SdlContext& context_;
	const world::MarketCatalog& catalog_;
	game::MarketPopupState state_;
	sdl::MarketPopupPainter painter_;
	std::map<world::MarketControl, void (MarketModal::*)()> actions_;
};

}  // namespace core
