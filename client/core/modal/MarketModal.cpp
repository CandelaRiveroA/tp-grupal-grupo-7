#include "core/modal/MarketModal.h"

#include "sdl/context/SdlContext.h"
#include "world/MarketCatalog.h"

namespace core {

MarketModal::MarketModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
			 sdl::TextRenderer& text, sdl::SheetCache& sheets,
			 const world::ContentCatalog& content, const world::CropCatalog& crops,
			 const world::MarketCatalog& catalog)
	: context_(context),
	  catalog_(catalog),
	  state_(catalog),
	  painter_(context, inventoryHud, text, sheets, content, crops, catalog.style()),
	  actions_{
		  {world::MarketControl::PrevPage, &MarketModal::prevPage},
		  {world::MarketControl::NextPage, &MarketModal::nextPage},
	  } {}

void MarketModal::open(const world::MarketOffer& offer) {
	if (state_.isOpen()) {
		if (state_.merchantId() == offer.merchantId) {
			return;
		}
		state_.close();
	}
	state_.open(offer);
}

bool MarketModal::isOpen() const { return state_.isOpen(); }

void MarketModal::close() { state_.close(); }

world::MarketControl MarketModal::controlAt(const world::PixelPoint& point) const {
	const world::MarketPopupLayout layout(context_.width(), context_.height(), catalog_.style());
	return layout.controlAt(point.x, point.y, state_.pages().size());
}

void MarketModal::onClick(const game::PointerClick& click, const ModalFrame& /*frame*/) {
	const auto action = actions_.find(controlAt(world::PixelPoint{click.x, click.y}));
	if (action != actions_.end()) {
		(this->*(action->second))();
	}
}

bool MarketModal::overControl(const world::PixelPoint& point,
			      const ModalFrame& /*frame*/) const {
	return controlAt(point) != world::MarketControl::None;
}

void MarketModal::draw(const ModalFrame& /*frame*/) {
	painter_.draw(state_.pages(), state_.pageIndex(), catalog_.titleOf(state_.merchantId()),
		      context_.width(), context_.height());
}

void MarketModal::prevPage() { state_.prevPage(); }

void MarketModal::nextPage() { state_.nextPage(); }

}  // namespace core
