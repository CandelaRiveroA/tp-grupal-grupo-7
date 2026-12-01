#pragma once

#include <map>

#include "core/modal/ControlModal.h"
#include "game/MarketPopupState.h"
#include "sdl/render/MarketPopupPainter.h"
#include "world/MarketPopupLayout.h"

namespace sdl {
class PanelPainter;
class SdlContext;
class SheetCache;
class TextRenderer;
}  // namespace sdl
namespace world {
class ContentCatalog;
class CropCatalog;
class MarketCatalog;
}  // namespace world

namespace core {

// El catálogo de un comerciante: estado, páginas y dibujo juntos.
class MarketModal: public ControlModal {
public:
    MarketModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                sdl::SheetCache& sheets, const world::ContentCatalog& content,
                const world::CropCatalog& crops, const world::MarketCatalog& catalog);

    // Abre la oferta; si ya está abierta la del mismo comerciante no hace
    // nada, si es de otro la reemplaza.
    void open(const world::MarketOffer& offer);

    bool isOpen() const override;
    void close() override;
    void draw(const ModalFrame& frame) override;

protected:
    ModalControl controlAt(const world::PixelPoint& point, const ModalFrame& frame) const override;

private:
    sdl::SdlContext& context_;
    const world::MarketCatalog& catalog_;
    game::MarketPopupState state_;
    sdl::MarketPopupPainter painter_;
    // Control del layout del catálogo -> control común de los popups.
    std::map<world::MarketControl, ModalControl> controls_;
};

}  // namespace core
