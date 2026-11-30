#include "game/MoveCommand.h"

namespace game {

protocol::ClientMessage MoveCommand::propose(world::Direction direction) const {
    return protocol::MoveMessage{wireDirections_.toWire(direction)};
}

protocol::ClientMessage MoveCommand::use(world::Direction direction, int slot) const {
    return protocol::PickMessage{wireDirections_.toWire(direction), static_cast<uint8_t>(slot)};
}

protocol::ClientMessage MoveCommand::take(world::Direction direction, int slot) const {
    return protocol::TakeMessage{wireDirections_.toWire(direction), static_cast<uint8_t>(slot)};
}

}  // namespace game
