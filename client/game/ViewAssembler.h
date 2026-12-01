#pragma once

#include <string>

#include "game/InteractionStarter.h"
#include "game/LocalWorldView.h"
#include "game/RemoteWorld.h"

namespace game {

// Arma la vista que consume el resto del cliente a partir de RemoteWorld.
// Cada tick: primero limpia los eventos del tick anterior y vence las
// ventanas de acción (beginTick), después de aplicar lo nuevo proyecta el
// mundo en la vista (assemble).
class ViewAssembler {
public:
    ViewAssembler(RemoteWorld& world, LocalWorldView& view, InteractionStarter& interactions);

    // Limpia los eventos del tick anterior. La ventana de la acción dura N
    // frames: se decrementa antes de aplicar el lote nuevo, así una ventana
    // recién abierta no pierde un frame.
    void beginTick();

    void assemble();

private:
    std::string nameFor(uint8_t playerId) const;

    // El jugador remoto como entidad de la vista (consume sus ventanas).
    ViewEntity playerEntity(uint8_t id, RemotePlayer& player) const;

    RemoteWorld& world_;
    LocalWorldView& view_;
    InteractionStarter& interactions_;
};

}  // namespace game
