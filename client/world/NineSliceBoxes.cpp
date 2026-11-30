#include "world/NineSliceBoxes.h"

namespace world {

NineSliceBoxes NineSliceLayout::boxes(const PixelBox& box, const int thickness) const {
    const int t = thickness;
    const int right = box.x + box.width - t;
    const int bottom = box.y + box.height - t;
    const int innerW = box.width - 2 * t;
    const int innerH = box.height - 2 * t;

    NineSliceBoxes out;
    out.corners[0] = {box.x, box.y, t, t};
    out.corners[1] = {right, box.y, t, t};
    out.corners[2] = {box.x, bottom, t, t};
    out.corners[3] = {right, bottom, t, t};
    out.edges[0] = {box.x + t, box.y, innerW, t};
    out.edges[1] = {box.x + t, bottom, innerW, t};
    out.edges[2] = {box.x, box.y + t, t, innerH};
    out.edges[3] = {right, box.y + t, t, innerH};
    out.center = {box.x + t, box.y + t, innerW, innerH};
    return out;
}

}  // namespace world
