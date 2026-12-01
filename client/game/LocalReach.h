#pragma once

#include "game/LocalWorldView.h"
#include "world/Grid.h"

namespace game {

// Hasta dónde llega el jugador local, según la posición que manda la fuente
// de estado. Es la única regla de alcance de las selecciones (plantar,
// colocar, la cama, los edificios). Sin jugador en la vista no alcanza nada.
class LocalReach {
public:
    // ¿La celda es una de las 4 vecinas en eje? Ni diagonales ni la propia.
    // El mensaje de "usar" solo lleva dirección: llega a esas 4 celdas (la
    // propia actúa "al frente"), así que un marcador fuera de ellas
    // invitaría a clicks que no hacen nada.
    bool touchesNeighbor(const LocalWorldView& view, const world::GridCell& cell) const;

    // ¿El jugador está sobre el área o en el anillo de interacción?
    bool near(const LocalWorldView& view, const world::GridCell& at,
              const world::GridSpan& span) const;
};

}  // namespace game
