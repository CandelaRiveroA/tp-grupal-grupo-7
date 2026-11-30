#include "game/InteractionSession.h"

#include <cstdlib>

namespace game {

void InteractionSession::start(const InteractionTarget& target, const int playerCellX,
                               const int playerCellY, const world::CreatureData& creature) {
    target_ = target;
    facing_ = facingToward(playerCellX, playerCellY, target.cellX, target.cellY);
    facingOverride_ = true;
    // N ciclos completos de la animación, con los mismos datos que usa
    // el avance de cuadros. Nunca 0: la ventana mínima es 1 tick.
    const int window = target.cycles * creature.actionCycleTicks(target.action);
    ticksRemaining_ = window > 0 ? window : 1;
}

bool InteractionSession::active() const { return ticksRemaining_ > 0; }

bool InteractionSession::advance() {
    if (ticksRemaining_ <= 0) {
        return false;
    }
    --ticksRemaining_;
    return ticksRemaining_ == 0;
}

const InteractionTarget& InteractionSession::target() const { return target_; }

void InteractionSession::mergePlayer(ViewEntity& player) {
    if (!facingOverride_) {
        return;
    }
    if (active()) {
        player.action = target_.action;
        player.facing = facing_;
        player.activeTool = target_.held;
        // Contenido genérico en las manos (la cosecha): lo dibuja el
        // overlay [held.*] resolviendo el contentId.
        player.activeContent = target_.heldContent;
        return;
    }
    if (player.action == world::ActionKind::Idle) {
        player.facing = facing_;
        return;
    }
    // El jugador hizo otra cosa: la fuente recupera el facing.
    facingOverride_ = false;
}

world::Direction InteractionSession::facingToward(const int fromX, const int fromY, const int toX,
                                                  const int toY) const {
    const int dx = toX - fromX;
    const int dy = toY - fromY;
    if (std::abs(dx) >= std::abs(dy)) {
        return dx >= 0 ? world::Direction::Right : world::Direction::Left;
    }
    return dy >= 0 ? world::Direction::Front : world::Direction::Back;
}

}  // namespace game
