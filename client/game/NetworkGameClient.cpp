#include "game/NetworkGameClient.h"

#include <cstddef>
#include <utility>

#include "game/GameConstants.h"

namespace game {

NetworkGameClient::NetworkGameClient(Socket&& socket, int toolUseDurationTicks,
                                     const world::CharacterCatalog& characters,
                                     const world::CropCatalog& crops,
                                     const std::string& localCharacterName):
        connection_(std::move(socket)),
        view_(),
        world_(),
        wire_(),
        interactions_(world_, characters, crops),
        mirror_(world_, view_, wire_, interactions_, characters,
                toolUseDurationTicks > 0 ? toolUseDurationTicks : 1),
        assembler_(world_, view_, interactions_),
        commands_(connection_, view_) {
    const ServerWelcome welcome = connection_.receiveWelcome();
    world_.localPlayerId = welcome.player_id;
    worldName_ = welcome.worldName;
    world_.names[world_.localPlayerId] = localCharacterName;
    // El primer update aplica el lote (y los eventos previos a él).
    initialMapId_ = connection_.receiveInitialBatch();
    connection_.start();
}

void NetworkGameClient::sendCommand(const protocol::ClientMessage& message) {
    connection_.send(message);
}

void NetworkGameClient::update(int /*iteration*/) {
    assembler_.beginTick();
    ServerMessage message = ServerLeave{0};
    for (std::size_t processed = 0;
         processed < kMessagesPerUpdate && connection_.tryReceive(message); ++processed) {
        mirror_.apply(message);
    }
    if (mirror_.overflowed()) {
        connection_.disconnect();
    }
    assembler_.assemble();
}

const LocalWorldView& NetworkGameClient::worldState() const { return view_; }

const std::string& NetworkGameClient::worldName() const { return worldName_; }

const std::string& NetworkGameClient::initialMapId() const { return initialMapId_; }

bool NetworkGameClient::connected() const { return connection_.connected(); }

void NetworkGameClient::sendChat(const std::string& text) { commands_.chat(text); }

void NetworkGameClient::receiveChat(const std::uint8_t playerId, const std::string& characterName,
                                    const std::string& text) {
    view_.addChatLine(ViewChatLine{playerId, characterName, text});
}

void NetworkGameClient::donateToCommunityCenter(const uint8_t setId) {
    commands_.donateToCommunityCenter(setId);
}

void NetworkGameClient::requestDiscard(const InventoryDiscard& discard) {
    commands_.discard(discard);
}

void NetworkGameClient::requestPlace(const FurniturePlacement& placement) {
    commands_.place(placement);
}

void NetworkGameClient::requestGrab(const FurnitureGrab& grab) { commands_.grab(grab); }

void NetworkGameClient::requestTransfer(const ContainerTransfer& transfer) {
    commands_.transfer(transfer);
}

}  // namespace game
