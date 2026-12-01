#include "game/SlotStacker.h"

#include <algorithm>

namespace game {

int SlotStacker::add(std::vector<ViewInventorySlot>& slotList, const std::string& contentId,
                     const int amount) const {
    const auto existing = std::find_if(
            slotList.begin(), slotList.end(),
            [&contentId](const ViewInventorySlot& slot) { return slot.contentId == contentId; });
    if (existing != slotList.end()) {
        existing->count += amount;
        return existing->slotIndex;
    }
    int index = 0;
    while (find(slotList, index) != nullptr) {
        ++index;
    }
    slotList.push_back({index, contentId, amount});
    return index;
}

bool SlotStacker::remove(std::vector<ViewInventorySlot>& slotList, const std::string& contentId,
                         const int amount) const {
    const auto found = std::find_if(
            slotList.begin(), slotList.end(),
            [&](const ViewInventorySlot& slot) { return slot.contentId == contentId; });
    if (found == slotList.end() || found->count < amount) {
        return false;
    }
    found->count -= amount;
    if (found->count == 0) {
        slotList.erase(found);
    }
    return true;
}

const ViewInventorySlot* SlotStacker::find(const std::vector<ViewInventorySlot>& slotList,
                                           const int slotIndex) const {
    const auto it = std::find_if(
            slotList.begin(), slotList.end(),
            [slotIndex](const ViewInventorySlot& slot) { return slot.slotIndex == slotIndex; });
    return it == slotList.end() ? nullptr : &*it;
}

}  // namespace game
