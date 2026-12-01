#pragma once

#include <string>
#include <vector>

#include "world/HudOverlayCatalog.h"
#include "world/PixelBox.h"

namespace world {

class HudSlotLayout {
public:
    explicit HudSlotLayout(const HudSlots& slots);

    std::vector<HudSlotGlyph> place(const std::string& text, const PixelBox& box) const;

private:
    std::string fitted(const std::string& text) const;
    bool numeric(const std::string& text) const;

    HudSlots slots_;
};

}  // namespace world
