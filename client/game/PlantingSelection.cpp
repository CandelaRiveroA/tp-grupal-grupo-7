#include "game/PlantingSelection.h"

#include <algorithm>

#include "game/GameConstants.h"
#include "game/LocalReach.h"

namespace game {

void PlantingSelection::observe(const LocalWorldView& view, const CarrySelection& carry,
                                const world::GridCell& hovered) {
    spot_.reset();
    // Un mueble en la mano se coloca (PlacementSelection), no se siembra.
    if (!carry.held().has_value() || carry.heldFootprint().has_value()) {
        return;
    }
    // Solo se marca donde un click siembra exactamente esa celda (el
    // mismo alcance que PlayerController::useToward).
    if (!LocalReach().touchesNeighbor(view, hovered)) {
        return;
    }
    // La celda ya tiene su cultivo: el marcador se pone
    // "ocupado" (el cuadrado rojo) en vez de disponible.
    const bool occupied = std::any_of(
            view.plantedCrops.begin(), view.plantedCrops.end(), [&hovered](const ViewCrop& crop) {
                return crop.cellX == hovered.column && crop.cellY == hovered.row;
            });
    if (occupied) {
        spot_ = PlantingSpot{hovered, world::BuildPlaceState::Placed};
        return;
    }
    // La tierra tratada (Dug) es la que se puede sembrar: el
    // marcador "disponible" va sobre ella. Otras consecuencias
    // (regar) no habilitan plantar por sí solas.
    const bool dug = std::any_of(view.groundEffects.begin(), view.groundEffects.end(),
                                 [&hovered](const ViewGroundEffect& effect) {
                                     return effect.cellX == hovered.column &&
                                            effect.cellY == hovered.row &&
                                            effect.consequence == world::GroundConsequence::Dug;
                                 });
    if (dug) {
        spot_ = PlantingSpot{hovered, world::BuildPlaceState::Available};
    }
}

const std::optional<PlantingSpot>& PlantingSelection::spot() const { return spot_; }

}  // namespace game
