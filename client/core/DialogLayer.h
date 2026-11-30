#pragma once

#include "game/DialogAnimator.h"
#include "game/LocalWorldView.h"
#include "game/ViewMotion.h"
#include "sdl/render/DialogPainter.h"
#include "world/DialogCatalog.h"
#include "world/ScenePixelMapper.h"

namespace sdl {
class SdlContext;
class Viewport;
}  // namespace sdl

namespace core {

// Lo que las entidades y los cultivos "dicen": la indicación viene en el
// estado y el catálogo dice cómo se ve. Se dibuja sobre el mundo, después
// de las entidades.
class DialogLayer {
public:
    DialogLayer(sdl::SdlContext& context, const world::DialogCatalog& catalog,
                const game::ViewMotion& motion);

    // Los ticks que dura la animación de una indicación (0 si no existe).
    int durationTicks(world::Indication indication) const;

    void draw(const game::LocalWorldView& presentation, int iteration,
              const world::ScenePixelMapper& cells, int cellPixelSize,
              const sdl::Viewport& viewport);

private:
    const game::ViewMotion& motion_;
    game::DialogAnimator animator_;
    world::DialogCatalog catalog_;
    sdl::DialogPainter painter_;
};

}  // namespace core
