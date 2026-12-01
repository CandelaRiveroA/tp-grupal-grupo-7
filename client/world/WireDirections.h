#pragma once

#include <map>

#include "common/common_constants.h"
#include "world/ViewDirection.h"

namespace world {

class WireDirections {
public:
    WireDirections();

    Direction fromWire(::Direction direction) const;

    ::Direction toWire(Direction direction) const;

private:
    std::map<::Direction, Direction> fromWire_;
    std::map<Direction, ::Direction> toWire_;
};

}  // namespace world
