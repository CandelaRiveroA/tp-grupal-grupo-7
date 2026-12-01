#include "game/LocalReach.h"

#include "game/AreaProximity.h"
#include "game/GameConstants.h"

namespace game {

bool LocalReach::touchesNeighbor(const LocalWorldView& view, const world::GridCell& cell) const {
    if (view.entities.empty()) {
        return false;
    }
    const ViewEntity& player = *view.localPlayer();
    const int dx = cell.column - player.cellX;
    const int dy = cell.row - player.cellY;
    return (dx == 0 && (dy == 1 || dy == -1)) || (dy == 0 && (dx == 1 || dx == -1));
}

bool LocalReach::near(const LocalWorldView& view, const world::GridCell& at,
                      const world::GridSpan& span) const {
    if (view.entities.empty()) {
        return false;
    }
    const ViewEntity& local = *view.localPlayer();
    // Sobre el área o en el anillo de una celda alrededor.
    return AreaProximity(kInteractRing).around(at, span, local.cellX, local.cellY);
}

}  // namespace game
