#include "game/InteractionStarter.h"

#include <algorithm>
#include <cstdlib>

#include "game/GameConstants.h"

namespace game {

InteractionStarter::InteractionStarter(const RemoteWorld& world,
                                       const world::CharacterCatalog& characters,
                                       const world::CropCatalog& crops):
        world_(world),
        characters_(characters),
        crops_(crops),
        starters_{{world::ItemKind::Milk, &InteractionStarter::startMilking},
                  {world::ItemKind::Egg, &InteractionStarter::startPickup}} {}

void InteractionStarter::onObtained(const std::string& contentId) {
    if (crops_.find(contentId) != nullptr) {
        startPickup();
        return;
    }
    const std::optional<world::ItemKind> item = contentIds_.itemKindFor(contentId);
    if (!item.has_value()) {
        return;
    }
    const auto starter = starters_.find(*item);
    if (starter != starters_.end()) {
        (this->*(starter->second))();
    }
}

void InteractionStarter::advance() { session_.advance(); }

void InteractionStarter::mergePlayer(ViewEntity& player) { session_.mergePlayer(player); }

void InteractionStarter::startMilking() {
    const auto player = world_.players.find(world_.localPlayerId);
    if (session_.active() || player == world_.players.end()) {
        return;
    }
    const RemotePlayer& self = player->second;
    for (const auto& [id, animal]: world_.animals) {
        // Lista para ordeñar = con indicación (la fuente la pone solo a las listas).
        if (!animal.indication.has_value() || std::abs(animal.cellX - self.cellX) > 1 ||
            std::abs(animal.cellY - self.cellY) > 1) {
            continue;
        }
        InteractionTarget target;
        target.action = world::ActionKind::Milk;
        target.cycles = kDefaultMilkCycles;
        target.targetId = id;
        target.cellX = animal.cellX;
        target.cellY = animal.cellY;
        session_.start(target, self.cellX, self.cellY,
                       characters_.dataFor(world::CreatureKind::Player));
        return;
    }
}

void InteractionStarter::startPickupAt(const RemotePlayer& self, const std::string& contentId,
                                       const int cellX, const int cellY, const int targetId) {
    InteractionTarget target;
    target.action = world::ActionKind::Pickup;
    target.cycles = kPickupCycles;
    // La recompensa la entrega el servidor (ServerObtained + el slot);
    // acá solo se anima.
    target.reward = contentId;
    target.heldContent = contentId;
    target.targetId = targetId;
    target.cellX = cellX;
    target.cellY = cellY;
    session_.start(target, self.cellX, self.cellY,
                   characters_.dataFor(world::CreatureKind::Player));
}

void InteractionStarter::startPickup() {
    if (session_.active()) {
        return;  // ya hay una interacción abierta (el ordeño va primero)
    }
    const auto player = world_.players.find(world_.localPlayerId);
    if (player == world_.players.end()) {
        return;
    }
    const RemotePlayer& self = player->second;
    // Mismo orden que World::take_item: las 8 vecinas fila por fila y, en
    // cada una, primero el ítem del piso y después el cultivo listo.
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const int cellX = self.cellX + dx;
            const int cellY = self.cellY + dy;
            for (std::size_t i = 0; i < world_.dropped.size(); ++i) {
                const ViewDroppedItem& item = world_.dropped[i];
                if (item.interactive && item.cellX == cellX && item.cellY == cellY) {
                    startPickupAt(self, item.contentId, cellX, cellY, static_cast<int>(i));
                    return;
                }
            }
            const auto crop = std::find_if(
                    world_.crops.begin(), world_.crops.end(), [cellX, cellY](const ViewCrop& c) {
                        return c.interactive && c.cellX == cellX && c.cellY == cellY;
                    });
            if (crop != world_.crops.end()) {
                // los cultivos no usan targetId
                startPickupAt(self, crop->cropId, cellX, cellY, -1);
                return;
            }
        }
    }
}

}  // namespace game
