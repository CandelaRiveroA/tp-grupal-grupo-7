#include "world/HudSlotLayout.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

#include "world/HudKeys.h"

namespace world {

HudSlotLayout::HudSlotLayout(const HudSlots& slots): slots_(slots) {}

std::vector<HudSlotGlyph> HudSlotLayout::place(const std::string& text, const PixelBox& box) const {
    const std::string shown = fitted(text);
    const int first = slots_.count - static_cast<int>(shown.size());
    std::vector<HudSlotGlyph> glyphs;
    for (std::size_t i = 0; i < shown.size(); ++i) {
        const int slot = first + static_cast<int>(i);
        const PixelBox cell{box.x + slots_.x + slot * slots_.width, box.y, slots_.width,
                            box.height};
        glyphs.push_back(HudSlotGlyph{cell, shown[i]});
    }
    return glyphs;
}

std::string HudSlotLayout::fitted(const std::string& text) const {
    const std::size_t count = static_cast<std::size_t>(slots_.count);
    if (text.size() <= count) {
        return text;
    }
    if (numeric(text)) {
        return std::string(count, kHudSaturatedChar);
    }
    return text.substr(text.size() - count);
}

bool HudSlotLayout::numeric(const std::string& text) const {
    return !text.empty() && std::all_of(text.begin(), text.end(), [](const char c) {
        return std::isdigit(static_cast<unsigned char>(c)) != 0;
    });
}

}  // namespace world
