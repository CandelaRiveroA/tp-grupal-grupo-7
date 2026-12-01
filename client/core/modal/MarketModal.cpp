#include "core/modal/MarketModal.h"

#include "sdl/context/SdlContext.h"
#include "world/MarketCatalog.h"

namespace core {

MarketModal::MarketModal(sdl::SdlContext& context, sdl::PanelPainter& panel,
                         sdl::TextRenderer& text, sdl::SheetCache& sheets,
                         const world::ContentCatalog& content, const world::CropCatalog& crops,
                         const world::MarketCatalog& catalog):
        context_(context),
        catalog_(catalog),
        state_(catalog),
        painter_(context, panel, text, sheets, content, crops, catalog.style()),
        controls_{
                {world::MarketControl::None, ModalControl::None},
                {world::MarketControl::PrevPage, ModalControl::PrevPage},
                {world::MarketControl::NextPage, ModalControl::NextPage},
        } {
    bind(ModalControl::PrevPage, [this] { state_.prevPage(); });
    bind(ModalControl::NextPage, [this] { state_.nextPage(); });
}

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

ModalControl MarketModal::controlAt(const world::PixelPoint& point,
                                    const ModalFrame& /*frame*/) const {
    const world::MarketPopupLayout layout(context_.width(), context_.height(), catalog_.style());
    return controls_.at(layout.controlAt(point.x, point.y, state_.pages().size()));
}

void MarketModal::draw(const ModalFrame& /*frame*/) {
    painter_.draw(state_.pages(), state_.pageIndex(), catalog_.titleOf(state_.merchantId()),
                  context_.width(), context_.height());
}

}  // namespace core
