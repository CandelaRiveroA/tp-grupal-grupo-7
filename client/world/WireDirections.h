#pragma once

#include <map>

#include "common/common_constants.h"
#include "world/ViewDirection.h"

namespace world {

// Traducción entre la dirección del protocolo (::Direction, UP/DOWN/...)
// y la de la vista (world::Direction, Back/Front/...). Una tabla por
// sentido (convención §4: mapa miembro, no switch).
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
