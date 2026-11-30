#include "core/modal/VictoryModal.h"

#include "sdl/context/SdlContext.h"
#include "world/VictoryLayout.h"

namespace core {

VictoryModal::VictoryModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
			   sdl::TextRenderer& text,
			   const sdl::PlayerAppearancePainter& appearance,
			   const world::VictoryConfig& config, SessionAudio& audio)
	: context_(context),
	  config_(config),
	  audio_(audio),
	  state_(),
	  painter_(context, inventoryHud, text, appearance, config) {}

bool VictoryModal::observe(const game::LocalWorldView& state) {
	return state_.observe(state, context_.width(), context_.height(), config_.confetti);
}

bool VictoryModal::isOpen() const { return state_.isOpen(); }

void VictoryModal::close() { state_.close(); }

bool VictoryModal::hitsContinue(const int x, const int y) const {
	return world::VictoryLayout(context_.width(), context_.height(), config_)
		.hitsContinue(x, y);
}

void VictoryModal::onClick(const game::PointerClick& click, const ModalFrame& /*frame*/) {
	if (hitsContinue(click.x, click.y)) {
		audio_.play(sdl::SoundId::Cancel);
		state_.close();
	}
}

bool VictoryModal::overControl(const world::PixelPoint& point,
			       const ModalFrame& /*frame*/) const {
	return hitsContinue(point.x, point.y);
}

void VictoryModal::draw(const ModalFrame& frame) {
	painter_.draw(state_, frame.state, context_.width(), context_.height());
}

}  // namespace core
