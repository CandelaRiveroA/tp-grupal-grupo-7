#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>

#include "game/CarrySelection.h"
#include "game/LocalWorldView.h"
#include "game/ViewMotion.h"
#include "world/CharacterAppearance.h"

namespace game {

enum class PhaseClock {
    Step,
    Action,
};

enum class ActionRole {
    Locomotion,
    Action,
};

struct ActionSpec {
    ActionRole role;
    PhaseClock clock;
    bool dominant = false;
};

class ActionResolver {
public:
    ActionResolver(const ViewMotion& motion, const CarrySelection& carry);

    world::ActionKind actionFor(const ViewEntity& entity, std::size_t index, int it) const;

    int phaseFor(const ViewEntity& entity, std::size_t index, int it) const;

    const std::optional<std::string>& heldContentId() const;
    const std::optional<std::string>& heldContentId(const ViewEntity& entity,
                                                    std::size_t index) const;

    PhaseClock clockFor(world::ActionKind action) const;

    bool isHoldingPose(world::ActionKind action) const;

private:
    world::ActionKind toolAction(const ViewEntity& entity) const;

    const ActionSpec& specFor(world::ActionKind action) const;

    const ViewMotion& motion_;
    const CarrySelection& carry_;

    std::map<world::ActionKind, ActionSpec> actionSpecs_;

    std::map<world::ActionKind, world::ActionKind> carryVariants_;

    std::map<world::ItemKind, world::ActionKind> toolActions_;
};

}  // namespace game
