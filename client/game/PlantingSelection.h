#pragma once

#include <optional>

#include "game/CarrySelection.h"
#include "game/LocalWorldView.h"
#include "world/BuildPlaceCatalog.h"
#include "world/Grid.h"

namespace game {

struct PlantingSpot {
    world::GridCell cell;
    world::BuildPlaceState state;
};

class PlantingSelection {
public:
    void observe(const LocalWorldView& view, const CarrySelection& carry,
                 const world::GridCell& hovered);

    const std::optional<PlantingSpot>& spot() const;

private:
    std::optional<PlantingSpot> spot_;
};

}  // namespace game
