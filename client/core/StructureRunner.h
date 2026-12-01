#pragma once

#include <map>
#include <string>

#include "core/SleepFlow.h"
#include "core/modal/CommunityModal.h"
#include "core/modal/NpcModal.h"
#include "core/modal/PopupStack.h"
#include "game/PlayerController.h"
#include "world/NpcCatalog.h"
#include "world/SceneDescription.h"

namespace core {

// Qué pasa al tocar un edificio del editor (mercado, centro comunitario,
// puertas): cada acción y cada popup especial es una entrada de una tabla.
class StructureRunner {
public:
    StructureRunner(game::PlayerController& player, const world::NpcCatalog& npcs,
                    NpcModal& npcModal, CommunityModal& community, PopupStack& popups,
                    const SleepFlow& sleep);

    void run(const world::SceneStructure& structure);

private:
    // Abre el popup de un NPC de npcs.toml por id (o el especial de ese id).
    void openPopup(const std::string& npcId);
    void openCommunity();

    game::PlayerController& player_;
    const world::NpcCatalog& npcs_;
    NpcModal& npcModal_;
    CommunityModal& community_;
    PopupStack& popups_;
    const SleepFlow& sleep_;
    std::map<world::StructureAction, void (StructureRunner::*)(const std::string&)> actions_;
    std::map<std::string, void (StructureRunner::*)()> specialPopups_;
};

}  // namespace core
