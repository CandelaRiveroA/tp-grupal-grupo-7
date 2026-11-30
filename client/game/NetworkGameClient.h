#pragma once

#include <cstdint>
#include <string>

#include "common/common_socket.h"
#include "game/GameClient.h"
#include "game/InteractionStarter.h"
#include "game/LocalWorldView.h"
#include "game/RemoteWorld.h"
#include "game/ServerCommands.h"
#include "game/ServerConnection.h"
#include "game/ServerStateMirror.h"
#include "game/ViewAssembler.h"
#include "game/WireTranslator.h"
#include "world/CharacterCatalog.h"
#include "world/CropCatalog.h"

namespace game {

// El GameClient real: habla con el servidor y le entrega al resto del
// cliente la vista del mundo. Solo compone: la conexión, el espejo del
// estado del servidor, el armado de la vista y los pedidos del jugador
// viven cada uno en su clase.
class NetworkGameClient: public GameClient {
public:
    // toolUseDurationTicks: cuánto dura la animación de golpe en el cliente.
    // Es presentación: el servidor avisa cuándo se usó la herramienta.
    // characters: duración de la animación de ordeñe (presentación).
    // localCharacterName: el nombre de PERSONAJE elegido al entrar (no el
    // usuario del login). Hoy el server no manda nombres, así que el del
    // jugador local lo pone el cliente; los demás quedan vacíos.
    // crops: los cultivos (crops.toml): su cosecha abre la animación de
    // recogida.
    NetworkGameClient(Socket&& socket, int toolUseDurationTicks,
                      const world::CharacterCatalog& characters,
                      const world::CropCatalog& crops,
                      const std::string& localCharacterName);

    void sendCommand(const protocol::ClientMessage& message) override;
    void update(int iteration) override;
    const LocalWorldView& worldState() const override;
    bool connected() const override;

    // Mundo de la partida informado por el servidor en el welcome.
    const std::string& worldName() const;

    // Mapa del primer lote completo, antes de crear la presentación.
    const std::string& initialMapId() const;

    void requestTransfer(const ContainerTransfer& transfer) override;
    void requestPlace(const FurniturePlacement& placement) override;
    void requestGrab(const FurnitureGrab& grab) override;
    void donateToCommunityCenter(uint8_t setId) override;
    void requestDiscard(const InventoryDiscard& discard) override;
    void sendChat(const std::string& text) override;
    void receiveChat(std::uint8_t playerId, const std::string& characterName,
                     const std::string& text) override;

private:
    ServerConnection connection_;
    std::string worldName_;
    std::string initialMapId_;
    LocalWorldView view_;
    RemoteWorld world_;
    WireTranslator wire_;
    InteractionStarter interactions_;
    ServerStateMirror mirror_;
    ViewAssembler assembler_;
    ServerCommands commands_;
};

}  // namespace game
