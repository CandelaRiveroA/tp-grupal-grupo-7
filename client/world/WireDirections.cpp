#include "world/WireDirections.h"

namespace world {

WireDirections::WireDirections():
        fromWire_{
                {::Direction::UP, Direction::Back},
                {::Direction::DOWN, Direction::Front},
                {::Direction::LEFT, Direction::Left},
                {::Direction::RIGHT, Direction::Right},
        },
        toWire_{
                {Direction::Back, ::Direction::UP},
                {Direction::Front, ::Direction::DOWN},
                {Direction::Left, ::Direction::LEFT},
                {Direction::Right, ::Direction::RIGHT},
        } {}

Direction WireDirections::fromWire(const ::Direction direction) const {
    return fromWire_.at(direction);
}

::Direction WireDirections::toWire(const Direction direction) const {
    return toWire_.at(direction);
}

}  // namespace world
