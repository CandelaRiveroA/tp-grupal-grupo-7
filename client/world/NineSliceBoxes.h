#pragma once

#include <array>

#include "world/PixelBox.h"

namespace world {

struct NineSliceBoxes {
    std::array<PixelBox, 4> corners;
    std::array<PixelBox, 4> edges;
    PixelBox center;
};

class NineSliceLayout {
public:
    NineSliceBoxes boxes(const PixelBox& box, int thickness) const;
};

}  // namespace world
