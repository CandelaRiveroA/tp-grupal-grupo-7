#pragma once

#include "game/LocalWorldView.h"
#include "sdl/render/SheetCache.h"
#include "world/DialogCatalog.h"

namespace sdl {
class SdlContext;
class Viewport;
}  // namespace sdl

namespace sdl {

class DialogPainter {
public:
    explicit DialogPainter(SdlContext& context);

    void draw(const world::DialogCatalog& catalog, world::Indication indication,
              const world::PixelRect& anchorBox, int animationTick, const Viewport& viewport);

private:
    SheetCache sheets_;
};

}  // namespace sdl
