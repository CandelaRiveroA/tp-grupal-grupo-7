#include "core/WorldTargeting.h"

#include <algorithm>
#include <string>

#include "game/AreaProximity.h"
#include "game/SlotStacker.h"

namespace core {

WorldTargeting::WorldTargeting(const world::SceneSwitcher& scenes, const world::NpcCatalog& npcs,
                               const game::NpcPlacementResolver& placements,
                               const game::EnterSelection& enter,
                               const game::StructureSelection& structures,
                               const game::ObjectPicker& picker, const game::ViewMotion& motion,
                               const world::FurnitureGeometry& furniture,
                               const game::PlayerController& player):
        scenes_(scenes),
        npcs_(npcs),
        placements_(placements),
        enter_(enter),
        structures_(structures),
        picker_(picker),
        motion_(motion),
        furniture_(furniture),
        player_(player) {}

const world::SceneDescription& WorldTargeting::scene() const { return scenes_.scene(); }

game::PickTarget WorldTargeting::pick(const world::PixelPoint& worldPoint,
                                      const game::LocalWorldView& view, const int iteration) const {
    return picker_.pick(worldPoint, view, motion_, iteration, scene().cellPixelSize);
}

world::NpcCells WorldTargeting::npcCells(const game::LocalWorldView& view) const {
    return placements_.cellsFrom(view, scene());
}

const world::NpcDef* WorldTargeting::npcAt(const world::PixelPoint& worldPoint,
                                           const world::NpcCells& cells) const {
    return npcs_.npcAt(scenes_.id(), worldPoint, scene().cellPixelSize, cells);
}

bool WorldTargeting::canInteractWith(const world::NpcDef& npc, const game::LocalWorldView& view,
                                     const world::NpcCells& cells) const {
    return placements_.canInteractWith(npc, view, cells);
}

bool WorldTargeting::canInteractWithMerchant(const std::string& id,
                                             const game::LocalWorldView& view) const {
    const world::NpcDef* npc = npcs_.find(id);
    return npc != nullptr && npc->room == scenes_.id() &&
           placements_.canInteractWith(*npc, view, npcCells(view));
}

bool WorldTargeting::isGrabbable(const game::PickTarget& target,
                                 const game::LocalWorldView& view) const {
    return target.kind == game::PickTarget::Kind::Furniture &&
           view.placedFurniture[target.index].interactive;
}

bool WorldTargeting::overInteractive(const world::PixelPoint& worldPoint,
                                     const game::PickTarget& target,
                                     const game::LocalWorldView& view,
                                     const world::NpcCells& cells) const {
    const world::NpcDef* npc = npcAt(worldPoint, cells);
    return isInteractive(target, view) || enter_.hits(worldPoint, view) ||
           structures_.hits(worldPoint, view) ||
           (npc != nullptr && canInteractWith(*npc, view, cells));
}

bool WorldTargeting::activeSlotOccupied(const game::LocalWorldView& view) const {
    return game::SlotStacker().find(view.inventory, player_.activeSlot()) != nullptr;
}

bool WorldTargeting::isInteractive(const game::PickTarget& target,
                                   const game::LocalWorldView& view) const {
    // El estado dice qué es interactivo; esto solo lo lee.
    if (target.kind == game::PickTarget::Kind::Furniture) {
        const game::ViewFurniture& furniture = view.placedFurniture[target.index];
        const world::NpcDef* prop = furniture_.prop(furniture.contentId);
        if (prop == nullptr || !prop->furnitureEnter.has_value()) {
            return furniture.interactive;
        }
        if (view.entities.empty()) {
            return false;
        }
        const std::optional<world::FurnitureShape> shape = furniture_.shapeOf(
                furniture.contentId, world::GridCell{furniture.cellX, furniture.cellY},
                world::ScenePixelMapper(scene().cellPixelSize));
        if (!shape.has_value()) {
            return false;
        }
        const game::ViewEntity& local = *view.localPlayer();
        return game::AreaProximity(game::kInteractRing)
                .around(shape->topLeft, shape->cells, local.cellX, local.cellY);
    }
    if (target.kind == game::PickTarget::Kind::Entity) {
        return view.entities[target.index].interactive;
    }
    if (target.kind == game::PickTarget::Kind::DroppedItem) {
        return view.droppedItems[target.index].interactive;
    }
    if (target.kind == game::PickTarget::Kind::Crop) {
        return view.plantedCrops[target.index].interactive;
    }
    return false;
}

bool WorldTargeting::isGiftTarget(const game::PickTarget& target,
                                  const game::LocalWorldView& view) const {
    // "Otro humano como nosotros, pero NO nosotros": mismo tipo Player y
    // un índice distinto del local. Lo decide la vista, no el render.
    if (target.kind != game::PickTarget::Kind::Entity || target.index == game::kLocalPlayerIndex ||
        target.index >= view.entities.size()) {
        return false;
    }
    if (view.entities[target.index].kind != world::CreatureKind::Player) {
        return false;
    }
    // El regalo es cuerpo a cuerpo: el mismo anillo que usa el servidor
    // para armar el pedido. Sin esto el click lejano abre el popup y el
    // emisor se queda esperando una respuesta que nunca llega.
    const game::ViewEntity& local = *view.localPlayer();
    const game::ViewEntity& other = view.entities[target.index];
    if (!game::AreaProximity(game::kInteractRing)
                 .around({local.cellX, local.cellY}, {1, 1}, other.cellX, other.cellY)) {
        return false;
    }
    // Solo se ofrece con algo transferible en el casillero activo: lo dice
    // el servidor (slot.tradable); con una herramienta o el casillero vacío
    // no se arma el pedido y el emisor quedaría esperando en vano.
    const int slot = player_.activeSlot();
    const auto held = std::find_if(view.inventory.begin(), view.inventory.end(),
                                   [slot](const game::ViewInventorySlot& inventorySlot) {
                                       return inventorySlot.slotIndex == slot;
                                   });
    return held != view.inventory.end() && held->tradable;
}

}  // namespace core
