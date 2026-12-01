#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "common/common_command.h"
#include "game/ContainerTransfer.h"
#include "game/FurnitureGrab.h"
#include "game/FurniturePlacement.h"
#include "game/InventoryDiscard.h"
#include "game/LocalWorldView.h"

namespace game {

class GameClient {
public:
    virtual ~GameClient() = default;

    virtual void sendCommand(const protocol::ClientMessage& message) = 0;

    virtual void sendChat(const std::string& text);

    virtual void receiveChat(std::uint8_t playerId, const std::string& characterName,
                             const std::string& text);

    virtual void donateToCommunityCenter(uint8_t setId);

    virtual void requestTransfer(const ContainerTransfer& transfer);

    virtual void requestPlace(const FurniturePlacement& placement);

    virtual void requestGrab(const FurnitureGrab& grab);

    virtual void requestDiscard(const InventoryDiscard& discard);

    virtual const LocalWorldView& worldState() const = 0;

    virtual bool connected() const;

    virtual void update(int iteration) = 0;
};

}  // namespace game
