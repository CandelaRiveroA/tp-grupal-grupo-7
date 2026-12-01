#pragma once

#include <vector>

#include "game/LocalWorldView.h"
#include "sdl/render/SheetCache.h"
#include "world/GroundCatalog.h"
#include "world/ScenePixelMapper.h"

namespace sdl {
class Viewport;
}

namespace sdl {

class GroundEffectPainter {
public:
    GroundEffectPainter(SheetCache& sheets, const world::GroundCatalog& ground);

    void draw(const std::vector<game::ViewGroundEffect>& effects,
              const world::ScenePixelMapper& mapper, const Viewport& viewport) const;

private:
    SheetCache& sheets_;
    const world::GroundCatalog& ground_;
};

}  // namespace sdl
