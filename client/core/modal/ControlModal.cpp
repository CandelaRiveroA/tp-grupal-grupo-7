#include "core/modal/ControlModal.h"

#include <utility>

namespace core {

void ControlModal::bind(const ModalControl control, std::function<void()> action) {
    actions_[control] = std::move(action);
}

void ControlModal::onClick(const game::PointerClick& click, const ModalFrame& frame) {
    const auto action = actions_.find(controlAt(world::PixelPoint{click.x, click.y}, frame));
    if (action != actions_.end()) {
        action->second();
    }
}

bool ControlModal::overControl(const world::PixelPoint& point, const ModalFrame& frame) const {
    return controlAt(point, frame) != ModalControl::None;
}

}  // namespace core
