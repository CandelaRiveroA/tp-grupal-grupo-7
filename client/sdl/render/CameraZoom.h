#pragma once

#include "world/ScenePixelMapper.h"

namespace sdl {

class CameraZoom {
public:
    double fitZoom(const world::PixelRect& worldBounds, int screenWidth, int screenHeight) const;

    int visibleSize(int screenSize, double zoom) const;

    int playVisibleSize(int screenSize, double zoom) const;

    int axisOffset(int targetCenter, int worldOrigin, int worldSize, int visibleSize,
                   int playVisibleSize) const;
};

}  // namespace sdl
