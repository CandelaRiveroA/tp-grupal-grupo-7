#include "game/LocalWorldView.h"

#include <algorithm>

#include "game/GameConstants.h"
#include "game/SlotStacker.h"

namespace game {

void LocalWorldView::addChatLine(const ViewChatLine& line) {
    chatLog.push_back(line);
    if (chatLog.size() > kChatHistoryMax) {
        chatLog.erase(chatLog.begin());
    }
    ++chatVersion;
}

int LocalWorldView::addInventoryContent(const std::string& contentId) {
    return SlotStacker().add(inventory, contentId, 1);
}

void LocalWorldView::placeInventoryContent(const int slotIndex, const std::string& contentId,
                                           const int count) {
    const auto it = std::find_if(
            inventory.begin(), inventory.end(),
            [&contentId](const ViewInventorySlot& slot) { return slot.contentId == contentId; });
    if (it != inventory.end()) {
        it->slotIndex = slotIndex;
        it->count = count;
        return;
    }
    inventory.push_back({slotIndex, contentId, count});
}

bool LocalWorldView::inventorySlotFree(const int slotIndex) const {
    return std::none_of(
            inventory.begin(), inventory.end(),
            [slotIndex](const ViewInventorySlot& slot) { return slot.slotIndex == slotIndex; });
}

const ViewEntity* LocalWorldView::localPlayer() const {
    if (entities.empty()) {
        return nullptr;
    }
    return &entities[kLocalPlayerIndex];
}

}  // namespace game
