#pragma once

#include "core/modal/ControlModal.h"
#include "game/CommunityBoardResolver.h"
#include "game/CommunityPopupState.h"
#include "sdl/render/CommunityPopupPainter.h"
#include "world/CommunityPopupStyle.h"

namespace game {
class GameClient;
}
namespace sdl {
class PanelPainter;
class SdlContext;
class SheetCache;
class TextRenderer;
}  // namespace sdl
namespace world {
class CharacterCatalog;
class CommunityCatalog;
class ContentCatalog;
class CropCatalog;
}  // namespace world

namespace core {

// El tablón del Centro Comunitario: páginas, ayuda y botón de donar.
class CommunityModal: public ControlModal {
public:
    CommunityModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                   sdl::SheetCache& sheets, const world::ContentCatalog& content,
                   const world::CropCatalog& crops, const world::CharacterCatalog& characters,
                   const world::CommunityCatalog& catalog, game::GameClient& client);

    void open();

    bool isOpen() const override;
    void close() override;
    // ESC: con la ayuda abierta cierra solo la ayuda.
    bool dismiss(int iteration) override;
    // Con la ayuda abierta cualquier click la cierra.
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    void draw(const ModalFrame& frame) override;

protected:
    ModalControl controlAt(const world::PixelPoint& point, const ModalFrame& frame) const override;

private:
    void donate();

    sdl::SdlContext& context_;
    sdl::TextRenderer& text_;
    const world::CommunityCatalog& catalog_;
    game::GameClient& client_;
    game::CommunityBoardResolver resolver_;
    sdl::CommunityPopupPainter painter_;
    game::CommunityPopupState state_;
};

}  // namespace core
