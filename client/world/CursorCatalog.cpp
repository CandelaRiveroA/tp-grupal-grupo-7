#include "world/CursorCatalog.h"

namespace world {

const SpriteVisual* CursorCatalog::find(CursorKind kind) const {
    const auto it = visuals.find(kind);
    return it == visuals.end() ? nullptr : &it->second;
}

PixelBox CursorCatalog::drawBoxAt(const SpriteVisual& visual, const PixelPoint& pointer) const {
    const int width = visual.drawnWidth > 0 ? visual.drawnWidth : visual.cellWidth;
    const int height = visual.drawnHeight > 0 ? visual.drawnHeight : visual.cellHeight;
    const int hotspotX = visual.cellWidth > 0 ? hotspot.x * width / visual.cellWidth : hotspot.x;
    const int hotspotY = visual.cellHeight > 0 ? hotspot.y * height / visual.cellHeight : hotspot.y;
    return PixelBox{pointer.x - hotspotX, pointer.y - hotspotY, width, height};
}

}  // namespace world
