#pragma once

#include "game/Interactor.h"
#include "game/LocalWorldView.h"
#include "world/CreatureCatalog.h"
#include "world/ViewDirection.h"

namespace game {

class InteractionSession {
public:
    void start(const InteractionTarget& target, int playerCellX, int playerCellY,
               const world::CreatureData& creature);

    bool active() const;

    bool advance();

    const InteractionTarget& target() const;

    void mergePlayer(ViewEntity& player);

private:
    world::Direction facingToward(int fromX, int fromY, int toX, int toY) const;

    InteractionTarget target_;
    world::Direction facing_ = world::Direction::Front;
    int ticksRemaining_ = 0;
    bool facingOverride_ = false;
};

}  // namespace game
