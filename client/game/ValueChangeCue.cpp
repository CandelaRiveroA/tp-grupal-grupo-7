#include "game/ValueChangeCue.h"

namespace game {

bool ValueChangeCue::update(const int value) {
    const bool changed = seen_.has_value() && value != *seen_;
    seen_ = value;
    return changed;
}

}  // namespace game
