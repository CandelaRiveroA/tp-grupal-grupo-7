#include "game/GameClient.h"

namespace game {

void GameClient::sendChat(const std::string& /*text*/) {}

void GameClient::receiveChat(std::uint8_t /*playerId*/, const std::string& /*characterName*/,
                             const std::string& /*text*/) {}

void GameClient::donateToCommunityCenter(uint8_t /*setId*/) {}

void GameClient::requestTransfer(const ContainerTransfer& /*transfer*/) {}

void GameClient::requestPlace(const FurniturePlacement& /*placement*/) {}

void GameClient::requestGrab(const FurnitureGrab& /*grab*/) {}

void GameClient::requestDiscard(const InventoryDiscard& /*discard*/) {}

bool GameClient::connected() const { return true; }

}  // namespace game
