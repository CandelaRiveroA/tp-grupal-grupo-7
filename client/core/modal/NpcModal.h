#pragma once

#include "core/modal/ModalPopup.h"
#include "sdl/render/NpcPopupPainter.h"

namespace sdl {
class PanelPainter;
class SdlContext;
class SheetCache;
class TextRenderer;
}  // namespace sdl
namespace world {
struct NpcDef;
}

namespace core {

// El popup de un NPC: el retrato y el texto que dicen sus datos. Los
// clicks no hacen nada (se cierra con ESC o al cambiar de escena).
class NpcModal: public ModalPopup {
public:
    NpcModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
             sdl::SheetCache& sheets);

    // Muestra al NPC; nullptr lo deja cerrado.
    void show(const world::NpcDef* npc);

    bool isOpen() const override;
    void close() override;
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
    void draw(const ModalFrame& frame) override;

private:
    sdl::SdlContext& context_;
    sdl::NpcPopupPainter painter_;
    const world::NpcDef* npc_ = nullptr;
};

}  // namespace core
