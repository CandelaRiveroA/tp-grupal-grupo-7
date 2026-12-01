#include "core/DialogLayer.h"

#include "sdl/render/Viewport.h"
#include "world/WorldConstants.h"

namespace core {

DialogLayer::DialogLayer(sdl::SdlContext& context, const world::DialogCatalog& catalog,
                         const game::ViewMotion& motion):
        motion_(motion), animator_(), catalog_(catalog), painter_(context) {}

int DialogLayer::durationTicks(const world::Indication indication) const {
    const world::DialogData* data = catalog_.find(indication);
    return data ? data->animation.durationTicks() : 0;
}

void DialogLayer::draw(const game::LocalWorldView& presentation, const int iteration,
                       const world::ScenePixelMapper& cells, const int cellPixelSize,
                       const sdl::Viewport& viewport) {
    animator_.observe(presentation, iteration);
    for (std::size_t i = 0; i < presentation.entities.size(); ++i) {
        const game::ViewEntity& entity = presentation.entities[i];
        if (!entity.indication.has_value()) {
            continue;
        }
        const world::PixelRect entityBox = motion_.drawBoxFor(entity, i, iteration, cellPixelSize);
        painter_.draw(catalog_, *entity.indication, entityBox,
                      animator_.animationTickFor(entity, iteration), viewport);
    }
    // Y los de los cultivos (p. ej. piden agua): mismo mecanismo, el dueño
    // es la celda de tierra donde se dibuja la planta.
    for (const game::ViewCrop& crop: presentation.plantedCrops) {
        if (!crop.indication.has_value()) {
            continue;
        }
        const world::PixelRect cropBox =
                cells.toPixels(world::GridCell{crop.cellX, crop.cellY}, world::kUnitCellSpan);
        painter_.draw(catalog_, *crop.indication, cropBox,
                      animator_.animationTickFor(crop, iteration), viewport);
    }
}

}  // namespace core
