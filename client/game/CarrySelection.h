#pragma once

#include <optional>
#include <string>

#include "game/LocalWorldView.h"
#include "world/ContentTraits.h"

namespace game {

class CarrySelection {
public:
    explicit CarrySelection(const world::ContentTraits& traits);

    void observe(const LocalWorldView& view, int activeSlot);

    const std::optional<std::string>& held() const;

    const std::optional<world::GridSpan>& heldFootprint() const;
    const std::optional<world::GridSpan>& heldSideFootprint() const;

private:
    const world::ContentTraits& traits_;
    std::optional<std::string> held_;
    std::optional<world::GridSpan> heldFootprint_;
    std::optional<world::GridSpan> heldSideFootprint_;
};

}  // namespace game
