#pragma once

#include <string>

#include "game/EnterSelection.h"
#include "game/LocalWorldView.h"
#include "game/NpcPlacementResolver.h"
#include "game/ObjectPicker.h"
#include "game/PlayerController.h"
#include "game/StructureSelection.h"
#include "game/ViewMotion.h"
#include "world/FurnitureGeometry.h"
#include "world/NpcCatalog.h"
#include "world/PixelBox.h"
#include "world/SceneSwitcher.h"

namespace core {

// Qué hay bajo un punto del mundo y qué se puede hacer con eso. Lo comparten
// el click, el agarrar y el cursor: la regla de "es interactivo" vive acá y
// en ningún otro lado. La fuente de estado decide; esto solo lo lee.
class WorldTargeting {
public:
    WorldTargeting(const world::SceneSwitcher& scenes, const world::NpcCatalog& npcs,
                   const game::NpcPlacementResolver& placements, const game::EnterSelection& enter,
                   const game::StructureSelection& structures, const game::ObjectPicker& picker,
                   const game::ViewMotion& motion, const world::FurnitureGeometry& furniture,
                   const game::PlayerController& player);

    // Lo que apunta el punto del mundo (muebles, jugadores, cultivos...).
    game::PickTarget pick(const world::PixelPoint& worldPoint, const game::LocalWorldView& view,
                          int iteration) const;

    // Los NPC de la escena con la celda que ocupan en esta vista.
    world::NpcCells npcCells(const game::LocalWorldView& view) const;

    // El NPC bajo el punto (nullptr si no hay) y si el jugador puede
    // interactuar con él desde donde está.
    const world::NpcDef* npcAt(const world::PixelPoint& worldPoint,
                               const world::NpcCells& cells) const;
    bool canInteractWith(const world::NpcDef& npc, const game::LocalWorldView& view,
                         const world::NpcCells& cells) const;

    // ¿El mercader (por id) está en esta escena y al alcance?
    bool canInteractWithMerchant(const std::string& id, const game::LocalWorldView& view) const;

    bool isInteractive(const game::PickTarget& target, const game::LocalWorldView& view) const;
    bool isGrabbable(const game::PickTarget& target, const game::LocalWorldView& view) const;

    // ¿El objetivo es OTRO jugador (no el local) al alcance y con algo
    // transferible en el casillero activo? Con una herramienta el server no
    // arma el pedido.
    bool isGiftTarget(const game::PickTarget& target, const game::LocalWorldView& view) const;

    // ¿Hay algo interactivo bajo el punto? Objetivo, cama, edificio o NPC.
    bool overInteractive(const world::PixelPoint& worldPoint, const game::PickTarget& target,
                         const game::LocalWorldView& view, const world::NpcCells& cells) const;

    // El casillero activo del inventario tiene algo.
    bool activeSlotOccupied(const game::LocalWorldView& view) const;

private:
    const world::SceneDescription& scene() const;

    const world::SceneSwitcher& scenes_;
    const world::NpcCatalog& npcs_;
    const game::NpcPlacementResolver& placements_;
    const game::EnterSelection& enter_;
    const game::StructureSelection& structures_;
    const game::ObjectPicker& picker_;
    const game::ViewMotion& motion_;
    const world::FurnitureGeometry& furniture_;
    const game::PlayerController& player_;
};

}  // namespace core
