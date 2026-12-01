#pragma once

#include <string>
#include <vector>

#include "game/LocalWorldView.h"

namespace game {

class SlotStacker {
public:
    int add(std::vector<ViewInventorySlot>& slotList, const std::string& contentId,
            int amount) const;

    bool remove(std::vector<ViewInventorySlot>& slotList, const std::string& contentId,
                int amount) const;

    const ViewInventorySlot* find(const std::vector<ViewInventorySlot>& slotList,
                                  int slotIndex) const;
};

}  // namespace game
