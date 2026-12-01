#pragma once

#include "game/Interactor.h"
#include "game/LocalWorldView.h"
#include "world/CreatureCatalog.h"
#include "world/ViewDirection.h"

namespace game {

// La interacción en curso del jugador local: la ventana (qué acción,
// cuánto, mirando a dónde, con qué en las manos) y su reflejo en la
// acción del jugador. UN único mecanismo para ordeñar, recoger,
// cosechar... (convención §9). La recompensa y el inventario los
// entrega el servidor: esto solo anima.
//
// La duración se mide con los MISMOS datos de la acción que usa la
// animación (contrato §10), así ventana y animación no se desfasan.
class InteractionSession {
public:
    // Abre la ventana sobre el objetivo, mirándolo desde la celda del
    // jugador. Duración = cycles × los datos de la acción (mínimo 1).
    void start(const InteractionTarget& target, int playerCellX, int playerCellY,
               const world::CreatureData& creature);

    bool active() const;

    // Avanza un tick. Devuelve true solo en el tick en que la ventana
    // se cierra.
    bool advance();

    const InteractionTarget& target() const;

    // Presentación: la acción/facing/en-manos del jugador mientras
    // dura; al terminar el facing se mantiene hasta que el jugador
    // haga otra cosa.
    void mergePlayer(ViewEntity& player);

private:
    // Dirección dominante desde una celda hacia otra (mirar al
    // objetivo).
    world::Direction facingToward(int fromX, int fromY, int toX, int toY) const;

    InteractionTarget target_;
    world::Direction facing_ = world::Direction::Front;
    int ticksRemaining_ = 0;
    bool facingOverride_ = false;
};

}  // namespace game
