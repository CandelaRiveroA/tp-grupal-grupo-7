#pragma once

#include <vector>

#include "game/LocalWorldView.h"
#include "sdl/render/SheetCache.h"
#include "world/CropCatalog.h"
#include "world/ScenePixelMapper.h"

namespace sdl {
class Viewport;
}

namespace sdl {

class CropPainter {
public:
    CropPainter(SheetCache& sheets, const world::CropCatalog& crops);

    void draw(const std::vector<game::ViewCrop>& planted, const world::ScenePixelMapper& mapper,
              const Viewport& viewport) const;

private:
    SheetCache& sheets_;
    const world::CropCatalog& crops_;
};

}  // namespace sdl
