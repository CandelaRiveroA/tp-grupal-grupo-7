#pragma once

#include <cstdint>
#include <string>

#include "game/ContainerTransfer.h"
#include "game/GameClient.h"
#include "game/LocalWorldView.h"
#include "game/ServerConnection.h"

namespace game {

// Los pedidos del jugador traducidos a mensajes del protocolo. Valida los
// rangos del wire antes de enviar: un pedido fuera de rango se descarta.
class ServerCommands {
public:
    ServerCommands(ServerConnection& connection, const LocalWorldView& view);

    void chat(const std::string& text);
    void donateToCommunityCenter(uint8_t setId);
    void discard(const InventoryDiscard& discard);
    void place(const FurniturePlacement& placement);
    void grab(const FurnitureGrab& grab);
    void transfer(const ContainerTransfer& transfer);

private:
    ServerConnection& connection_;
    const LocalWorldView& view_;
};

}  // namespace game
