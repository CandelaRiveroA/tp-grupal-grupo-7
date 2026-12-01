#include "core/modal/NpcModal.h"

#include "sdl/context/SdlContext.h"

namespace core {

NpcModal::NpcModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                   sdl::SheetCache& sheets):
        context_(context), painter_(context, panel, text, sheets) {}

void NpcModal::show(const world::NpcDef* npc) { npc_ = npc; }

bool NpcModal::isOpen() const { return npc_ != nullptr; }

void NpcModal::close() { npc_ = nullptr; }

void NpcModal::onClick(const game::PointerClick& /*click*/, const ModalFrame& /*frame*/) {}

bool NpcModal::overControl(const world::PixelPoint& /*point*/, const ModalFrame& /*frame*/) const {
    return false;
}

void NpcModal::draw(const ModalFrame& /*frame*/) {
    painter_.draw(*npc_, context_.width(), context_.height());
}

}  // namespace core
