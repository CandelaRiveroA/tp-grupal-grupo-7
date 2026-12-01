#pragma once

#include "sdl/render/SheetCache.h"
#include "world/BuildPlaceCatalog.h"
#include "world/Grid.h"
#include "world/ScenePixelMapper.h"

namespace sdl {
class SdlContext;
class Viewport;
}  // namespace sdl

namespace sdl {

class BuildPlacePainter {
public:
    explicit BuildPlacePainter(SdlContext& context);

    void draw(const world::BuildPlaceCatalog& catalog, world::BuildPlaceState state,
              const world::GridCell& cell, const world::ScenePixelMapper& mapper,
              const Viewport& viewport);

private:
    SheetCache sheets_;
};

}  // namespace sdl
