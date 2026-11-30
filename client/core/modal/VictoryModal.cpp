#include "core/modal/VictoryModal.h"

#include "sdl/context/SdlContext.h"
#include "world/VictoryLayout.h"

namespace core {

VictoryModal::VictoryModal(sdl::SdlContext& context, sdl::PanelPainter& panel,
                           sdl::TextRenderer& text, const sdl::PlayerAppearancePainter& appearance,
                           const world::VictoryConfig& config, SessionAudio& audio):
        context_(context),
        config_(config),
        audio_(audio),
        state_(),
        painter_(context, panel, text, appearance, config) {}

bool VictoryModal::observe(const game::LocalWorldView& state) {
    const bool opened =
            state_.observe(state, context_.width(), context_.height(), config_.confetti);
    if (opened) {
        audio_.play(sdl::SoundId::VictoryWon);
    }
    return opened;
}

bool VictoryModal::isOpen() const { return state_.isOpen(); }

void VictoryModal::close() {
    // closeAll pasa por acá con la victoria ya cerrada: ahí no hay nada que cortar.
    if (state_.isOpen()) {
        audio_.stop(sdl::SoundId::VictoryWon);
    }
    state_.close();
}

bool VictoryModal::hitsContinue(const int x, const int y) const {
    return world::VictoryLayout(context_.width(), context_.height(), config_).hitsContinue(x, y);
}

void VictoryModal::onClick(const game::PointerClick& click, const ModalFrame& /*frame*/) {
    if (hitsContinue(click.x, click.y)) {
        audio_.play(sdl::SoundId::Cancel);
        close();
    }
}

bool VictoryModal::overControl(const world::PixelPoint& point, const ModalFrame& /*frame*/) const {
    return hitsContinue(point.x, point.y);
}

void VictoryModal::draw(const ModalFrame& frame) {
    painter_.draw(state_, frame.state, context_.width(), context_.height());
}

}  // namespace core
