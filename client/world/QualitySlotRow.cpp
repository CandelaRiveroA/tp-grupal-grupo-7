#include "world/QualitySlotRow.h"

#include <algorithm>

namespace world {

QualitySlotRow::QualitySlotRow(const QualitySlotStyle& style): style_(style) {}

PixelBox QualitySlotRow::slotBox(const int left, const int top, const std::size_t index) const {
    const int x = left + static_cast<int>(index) * (style_.size + style_.gap);
    return PixelBox{x, top, style_.size, style_.size};
}

PixelBox QualitySlotRow::spriteBox(const PixelBox& slot) const {
    const PixelBox inner = slot.inset(style_.border + style_.pad);
    return PixelBox{inner.x, inner.y, std::max(1, inner.width), std::max(1, inner.height)};
}

int QualitySlotRow::width(const std::size_t count) const {
    if (count == 0) {
        return 0;
    }
    const int n = static_cast<int>(count);
    return n * style_.size + (n - 1) * style_.gap;
}

}  // namespace world
