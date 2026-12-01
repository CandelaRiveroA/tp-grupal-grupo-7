#include "core/WorldClickRouter.h"

#include "world/WorldConstants.h"

namespace core {

WorldClickRouter::WorldClickRouter(game::PlayerController& player,
                                   game::PlacementSelection& placement,
                                   game::FurnitureOrientation& orientation, NpcModal& npcModal,
                                   const world::MarketCatalog& market,
                                   const game::EnterSelection& enter,
                                   const game::StructureSelection& structures,
                                   StructureRunner& structureRunner, PropInteraction& props,
                                   SleepFlow& sleep, const WorldTargeting& targeting):
        player_(player),
        placement_(placement),
        orientation_(orientation),
        npcModal_(npcModal),
        market_(market),
        enter_(enter),
        structures_(structures),
        structureRunner_(structureRunner),
        props_(props),
        sleep_(sleep),
        targeting_(targeting) {}

void WorldClickRouter::route(const WorldClick& click) {
    if (placeFurniture() || touchNpc(click) || touchBed(click) || touchStructure(click) ||
        touchPicked(click)) {
        return;
    }
    player_.useToward(click.cells.toCell(click.world), click.pressed);
}

bool WorldClickRouter::placeFurniture() {
    // Con un mueble en la mano el click lo coloca donde muestra la vista
    // previa; si ese lugar no es válido no pasa nada (y no se usa la
    // herramienta).
    const std::optional<game::PlacementSpot>& spot = placement_.spot();
    if (!spot.has_value()) {
        return false;
    }
    if (spot->valid) {
        player_.place(spot->source, spot->facing);
        orientation_.reset();
    }
    return true;
}

bool WorldClickRouter::touchNpc(const WorldClick& click) {
    const world::NpcDef* npc = targeting_.npcAt(click.world, click.npcCells);
    if (npc == nullptr) {
        return false;
    }
    if (!targeting_.canInteractWith(*npc, click.state, click.npcCells)) {
        return true;
    }
    if (!npc->hasPopup()) {
        // Objeto animado (cofre): el click lo abre o lo cierra.
        props_.clickNpc(*npc, click.npcCells, click.iteration);
        return true;
    }
    npcModal_.show(npc);
    if (market_.hasMerchant(npc->id)) {
        player_.interact();
    }
    return true;
}

bool WorldClickRouter::touchBed(const WorldClick& click) {
    // La cama. Caminar hasta ella lo decide EnterSelection; el popup lo abre
    // el server (ServerSleep) al pisarla. Si ya estoy adentro (sin walkTo),
    // el click pide dormir con Take, que la registra.
    const game::EnterClick enterClick = enter_.clickAt(click.world, click.state);
    if (!enterClick.hit) {
        return false;
    }
    if (enterClick.walkTo.has_value()) {
        player_.walkTo(*enterClick.walkTo);
    } else if (enterClick.ask) {
        player_.interact();
    }
    return true;
}

bool WorldClickRouter::touchStructure(const WorldClick& click) {
    // Un edificio del editor: lejos no hace nada (como la cama), y en ambos
    // casos el click se consume.
    const game::StructureClick structureClick = structures_.clickAt(click.world, click.state);
    if (!structureClick.hit) {
        return false;
    }
    if (structureClick.inRange) {
        structureRunner_.run(*structureClick.structure);
    }
    return true;
}

bool WorldClickRouter::touchPicked(const WorldClick& click) {
    const game::LocalWorldView& state = click.state;
    const game::PickTarget clicked = targeting_.pick(click.world, state, click.iteration);
    if (clicked.kind == game::PickTarget::Kind::Furniture) {
        // Un mueble contenedor al alcance (cofre colocado): el click lo
        // abre. Levantarlo es con la tecla de recoger (Take). Va antes del
        // resto de los muebles: un cofre interactivo se abre, no se camina
        // como la cama.
        if (props_.openFurniture(state.placedFurniture[clicked.index])) {
            return true;
        }
        if (targeting_.isInteractive(clicked, state)) {
            const game::ViewFurniture& furniture = state.placedFurniture[clicked.index];
            // Solo la cama es transitable: caminar hacia un mueble sólido
            // nunca llega (el servidor rechaza el paso) y deja el
            // auto-movimiento trabado. Levantar muebles es con Take.
            if (furniture.contentId == world::kBedContentId) {
                const game::ViewEntity& local = *state.localPlayer();
                if (local.cellX == furniture.cellX && local.cellY == furniture.cellY) {
                    player_.interact();
                } else {
                    player_.walkTo(world::GridCell{furniture.cellX, furniture.cellY});
                }
            }
        }
        return true;
    }
    // Otro jugador: ofrecer un regalo. El click no dispara la herramienta
    // ni la interacción.
    if (targeting_.isGiftTarget(clicked, state)) {
        sleep_.showGiftOffer();
        return true;
    }
    if (clicked.kind != game::PickTarget::Kind::None && targeting_.isInteractive(clicked, state)) {
        player_.interact();
        return true;
    }
    return false;
}

}  // namespace core
