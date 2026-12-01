#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>

#include "world/CharacterAppearance.h"

namespace world {

enum class CreatureKind {
    Player,
    Chicken,
    Cow,
    Orc,
    Skeleton,
    Vampire,
    Skull,

    SkullFire,

    SkullFireGreen,
};

struct MoveCadence {
    int stepTicks;
    int frameTicks;
};

struct HoldPresentation {
    int offsetY = 0;
    double scale = 1.0;

    std::map<std::string, double> contentScale;
};

struct DirectionAppearance {
    std::map<ActionKind, ActionData> actions;
    bool mirrored = false;
};

struct CreatureData {
    std::array<DirectionAppearance, 4> directions;
    MoveCadence cadence{0, 0};

    HoldPresentation hold;

    int actionWindowTicks(ActionKind action) const;

    int toolUseDurationTicks() const;

    int actionCycleTicks(ActionKind action) const;
};

}  // namespace world
