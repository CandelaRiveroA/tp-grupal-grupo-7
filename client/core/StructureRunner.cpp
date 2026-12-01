#include "core/StructureRunner.h"

#include "core/Constants.h"

namespace core {

StructureRunner::StructureRunner(game::PlayerController& player, const world::NpcCatalog& npcs,
                                 NpcModal& npcModal, CommunityModal& community, PopupStack& popups,
                                 const SleepFlow& sleep):
        player_(player),
        npcs_(npcs),
        npcModal_(npcModal),
        community_(community),
        popups_(popups),
        sleep_(sleep),
        actions_{{world::StructureAction::Popup, &StructureRunner::openPopup}},
        specialPopups_{{core::kNpcIdCommunityCenter, &StructureRunner::openCommunity}} {}

void StructureRunner::run(const world::SceneStructure& structure) {
    if (structure.action == world::StructureAction::EnterMap && structure.door.has_value()) {
        player_.walkTo(*structure.door);
        return;
    }
    const auto action = actions_.find(structure.action);
    if (action != actions_.end()) {
        (this->*(action->second))(structure.target);
    }
}

void StructureRunner::openPopup(const std::string& npcId) {
    const auto special = specialPopups_.find(npcId);
    if (special != specialPopups_.end()) {
        (this->*(special->second))();
        return;
    }
    npcModal_.show(npcs_.find(npcId));
}

void StructureRunner::openCommunity() {
    if (!popups_.anyOpen() && !sleep_.modal()) {
        community_.open();
    }
}

}  // namespace core
