#pragma once

#include <optional>

#include "core/PropInteraction.h"
#include "core/StructureRunner.h"
#include "core/WorldTargeting.h"
#include "core/modal/NpcModal.h"
#include "game/EnterSelection.h"
#include "game/FurnitureOrientation.h"
#include "game/PlacementSelection.h"
#include "game/PlayerController.h"
#include "game/StructureSelection.h"
#include "world/MarketCatalog.h"
#include "world/ScenePixelMapper.h"

namespace core {

// Lo que hace falta saber del tick para resolver un click sobre el mundo.
struct WorldClick {
    const game::LocalWorldView& state;
    int iteration;
    world::PixelPoint world;
    const world::NpcCells& npcCells;
    const world::ScenePixelMapper& cells;
    std::optional<world::Direction> pressed;
};

// Qué hace un click sobre el mundo libre, en orden de prioridad: colocar el
// mueble en la mano, tocar un NPC, la cama, un edificio, un mueble u otro
// jugador. Lo que no cae en nada usa la herramienta hacia esa celda. La
// fuente de estado decide el resultado de cada intención.
class WorldClickRouter {
public:
    WorldClickRouter(game::PlayerController& player, game::PlacementSelection& placement,
                     game::FurnitureOrientation& orientation, NpcModal& npcModal,
                     const world::MarketCatalog& market, const game::EnterSelection& enter,
                     const game::StructureSelection& structures, StructureRunner& structureRunner,
                     PropInteraction& props, SleepFlow& sleep, const WorldTargeting& targeting);

    void route(const WorldClick& click);

private:
    // Cada paso devuelve true si consumió el click.
    bool placeFurniture();
    bool touchNpc(const WorldClick& click);
    bool touchBed(const WorldClick& click);
    bool touchStructure(const WorldClick& click);
    bool touchPicked(const WorldClick& click);

    game::PlayerController& player_;
    game::PlacementSelection& placement_;
    game::FurnitureOrientation& orientation_;
    NpcModal& npcModal_;
    const world::MarketCatalog& market_;
    const game::EnterSelection& enter_;
    const game::StructureSelection& structures_;
    StructureRunner& structureRunner_;
    PropInteraction& props_;
    SleepFlow& sleep_;
    const WorldTargeting& targeting_;
};

}  // namespace core
