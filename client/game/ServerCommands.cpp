#include "game/ServerCommands.h"

#include "game/FurnitureKey.h"
#include "world/WorldConstants.h"

namespace game {

ServerCommands::ServerCommands(ServerConnection& connection, const LocalWorldView& view):
        connection_(connection), view_(view) {}

void ServerCommands::chat(const std::string& text) {
    // El servidor reparte el mensaje (broadcast o privado) y lo devuelve en
    // un ServerChat: no hacemos eco local para no verlo dos veces.
    connection_.send(protocol::ChatMessage{text});
}

void ServerCommands::donateToCommunityCenter(const uint8_t setId) {
    connection_.send(protocol::DonateCommunityMessage{setId});
}

void ServerCommands::discard(const InventoryDiscard& discard) {
    if (discard.slot < 0 || discard.slot > 255 || discard.amount <= 0 || discard.amount > 255) {
        return;
    }
    connection_.send(protocol::DiscardMessage{static_cast<uint8_t>(discard.slot),
                                              static_cast<uint8_t>(discard.amount)});
}

void ServerCommands::place(const FurniturePlacement& placement) {
    if (placement.slot < 0 || placement.slot > 255 || placement.cell.column < 0 ||
        placement.cell.column > 65535 || placement.cell.row < 0 || placement.cell.row > 65535) {
        return;
    }
    connection_.send(protocol::PlaceFurnitureMessage{
            static_cast<uint16_t>(placement.cell.column), static_cast<uint16_t>(placement.cell.row),
            static_cast<uint8_t>(placement.slot), static_cast<uint8_t>(placement.facing)});
}

void ServerCommands::grab(const FurnitureGrab& grab) {
    if (grab.cell.column < 0 || grab.cell.column > 65535 || grab.cell.row < 0 ||
        grab.cell.row > 65535) {
        return;
    }
    connection_.send(protocol::GrabFurnitureMessage{static_cast<uint16_t>(grab.cell.column),
                                                    static_cast<uint16_t>(grab.cell.row)});
}

void ServerCommands::transfer(const ContainerTransfer& transfer) {
    if (!view_.openContainer || transfer.slotIndex < 0 || transfer.slotIndex > 255 ||
        transfer.amount <= 0 || transfer.amount > 255) {
        return;
    }
    const auto cell = *view_.openContainer;
    const std::string key =
            FurnitureKey().of(ViewFurniture{world::kChestContentId, cell.column, cell.row});
    if (transfer.containerId != key) {
        return;
    }
    connection_.send(protocol::ContainerTransferMessage{
            static_cast<uint16_t>(cell.column), static_cast<uint16_t>(cell.row),
            transfer.direction == TransferDirection::ToContainer ?
                    protocol::ContainerDirection::ToContainer :
                    protocol::ContainerDirection::ToInventory,
            static_cast<uint8_t>(transfer.slotIndex), static_cast<uint8_t>(transfer.amount)});
}

}  // namespace game
