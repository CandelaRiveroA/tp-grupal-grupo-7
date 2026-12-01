#pragma once

#include "game/LocalWorldView.h"

namespace game {

class ViewDecorator {
public:
    virtual ~ViewDecorator() = default;

    virtual void decorate(LocalWorldView& view) const = 0;
};

}  // namespace game
