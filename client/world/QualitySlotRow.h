#pragma once

#include <cstddef>

#include "world/PixelBox.h"

namespace world {

struct QualitySlotStyle {
    int size = 0;
    int gap = 0;
    int pad = 0;
    int border = 0;
};

class QualitySlotRow {
public:
    explicit QualitySlotRow(const QualitySlotStyle& style);

    PixelBox slotBox(int left, int top, std::size_t index) const;
    PixelBox spriteBox(const PixelBox& slot) const;
    int width(std::size_t count) const;

private:
    QualitySlotStyle style_;
};

}  // namespace world
