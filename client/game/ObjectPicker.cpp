#include "game/ObjectPicker.h"

#include "world/DroppedItemLayout.h"
#include "world/TopmostHit.h"
#include "world/WorldConstants.h"

namespace game {

ObjectPicker::ObjectPicker(const world::ContentCatalog& content,
                           const world::FurnitureGeometry& furniture):
        content_(content), furniture_(furniture) {}

PickTarget ObjectPicker::pick(const world::PixelPoint& worldPoint, const LocalWorldView& view,
                              const ViewMotion& motion, const int iteration,
                              const int cellPixelSize) const {
    // Entidades arriba de los ítems del piso (orden de dibujo); dentro
    // de cada lista, la última dibujada es la de más arriba.
    const world::TopmostHit topmost;
    if (const auto index =
                topmost.find(view.entities, worldPoint,
                             [&](const ViewEntity& entity,
                                 const std::size_t i) -> std::optional<world::PixelRect> {
                                 return motion.drawBoxFor(entity, i, iteration, cellPixelSize);
                             })) {
        return PickTarget{PickTarget::Kind::Entity, *index};
    }

    const world::ScenePixelMapper mapper(cellPixelSize);
    const world::DroppedItemLayout items;
    if (const auto index = topmost.find(
                view.droppedItems, worldPoint,
                [&](const ViewDroppedItem& item, std::size_t) -> std::optional<world::PixelRect> {
                    const world::SpriteVisual* visual = content_.find(item.contentId);
                    if (visual == nullptr) {
                        return std::nullopt;
                    }
                    return items.rectFor(mapper.toPixels(world::GridCell{item.cellX, item.cellY},
                                                         world::kUnitCellSpan),
                                         *visual);
                })) {
        return PickTarget{PickTarget::Kind::DroppedItem, *index};
    }

    // Cultivos plantados al fondo (orden de dibujo): su caja es la
    // celda de tierra donde se dibuja la planta.
    if (const auto index = topmost.find(
                view.plantedCrops, worldPoint,
                [&](const ViewCrop& crop, std::size_t) -> std::optional<world::PixelRect> {
                    return mapper.toPixels(world::GridCell{crop.cellX, crop.cellY},
                                           world::kUnitCellSpan);
                })) {
        return PickTarget{PickTarget::Kind::Crop, *index};
    }

    // Muebles colocados al fondo: la caja es la de su sprite entero
    // (todas sus partes: tapa y base cuentan como UNA unidad).
    if (const auto index = topmost.find(
                view.placedFurniture, worldPoint,
                [&](const ViewFurniture& piece, std::size_t) -> std::optional<world::PixelRect> {
                    const std::optional<world::FurnitureShape> shape = furniture_.shapeOf(
                            piece.contentId, world::GridCell{piece.cellX, piece.cellY}, mapper,
                            piece.facing);
                    if (!shape.has_value()) {
                        return std::nullopt;
                    }
                    return shape->box;
                })) {
        return PickTarget{PickTarget::Kind::Furniture, *index};
    }

    return PickTarget{};
}
}  // namespace game
