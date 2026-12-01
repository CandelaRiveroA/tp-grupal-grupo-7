#pragma once

#include <optional>
#include <string>

#include "world/CharacterAppearance.h"
#include "world/ItemKind.h"

namespace game {

struct InteractionTarget {
    world::ActionKind action;

    int cycles = 1;

    std::string reward;

    std::optional<world::ItemKind> held;

    std::optional<std::string> heldContent;

    int targetId = -1;

    int cellX = 0;
    int cellY = 0;
};

class Interactor {
public:
    virtual ~Interactor() = default;

    virtual std::optional<InteractionTarget> findTargetNear(int cellX, int cellY) const = 0;

    virtual void onInteractionStarted(const InteractionTarget& target) = 0;

    virtual void onInteractionFinished(const InteractionTarget& target) = 0;
};

}  // namespace game
