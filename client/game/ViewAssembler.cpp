#include "game/ViewAssembler.h"

#include <algorithm>
#include <utility>

namespace game {

ViewAssembler::ViewAssembler(RemoteWorld& world, LocalWorldView& view,
                             InteractionStarter& interactions):
        world_(world), view_(view), interactions_(interactions) {}

void ViewAssembler::beginTick() {
    view_.notices.clear();
    view_.giftAcceptedPlayers.clear();
    view_.resourceHits.clear();
    view_.dayEnded = false;
    view_.dayChanged = false;
    view_.giftAnswered = false;
    view_.setCompleted = 0;
    view_.victory = false;
    view_.marketOffer.reset();
    for (auto& entry: world_.players) {
        entry.second.moving = false;
    }
    for (auto& entry: world_.enemies) {
        RemoteEnemy& remote = entry.second;
        if (remote.actionRemaining > 0 && --remote.actionRemaining == 0 &&
            remote.entity.action != world::ActionKind::Death) {
            remote.entity.action = world::ActionKind::Idle;
        }
    }
}

std::string ViewAssembler::nameFor(const uint8_t playerId) const {
    const auto name = world_.names.find(playerId);
    return name != world_.names.end() ? name->second : std::string{};
}

ViewEntity ViewAssembler::playerEntity(const uint8_t id, RemotePlayer& player) const {
    const bool usingTool = player.toolUseRemaining > 0;
    if (usingTool) {
        --player.toolUseRemaining;
    }
    if (player.reactionRemaining > 0) {
        --player.reactionRemaining;
    }
    ViewEntity entity{world::CreatureKind::Player,
                      player.cellX,
                      player.cellY,
                      player.facing,
                      player.moving,
                      player.moving ? world::ActionKind::Walk : world::ActionKind::Idle,
                      std::nullopt};
    entity.sleeping = std::find(world_.sleepers.begin(), world_.sleepers.end(), id) !=
                      world_.sleepers.end();
    entity.id = id;
    entity.appearance = player.appearance;
    entity.carriedContent = player.carriedContent;
    entity.displayName = nameFor(id);
    if (usingTool) {
        entity.action = world::ActionKind::UseTool;
        entity.activeTool = player.activeTool;
    }
    // La reacción al daño manda sobre el golpe en curso: el desmayo sobre
    // todo (terminal hasta que la vida vuelva), la titilación solo mientras
    // dura su ventana.
    if (player.reaction == world::ActionKind::Faint) {
        entity.action = world::ActionKind::Faint;
        entity.facing = world::Direction::Front;
        // Muerte o desmayo: las Z aparecen una vez sobre el jugador y se van
        // solas (hide_at_end); al despertar la indicación se quita.
        entity.indication = world::Indication::NoEnergy;
    } else if (player.reaction == world::ActionKind::Damage && player.reactionRemaining > 0) {
        entity.action = world::ActionKind::Damage;
    }
    return entity;
}

void ViewAssembler::assemble() {
    // La entidad 0 es siempre el jugador local (la vista lo asume).
    view_.entities.clear();
    for (auto& [id, player]: world_.players) {
        const ViewEntity entity = playerEntity(id, player);
        if (id == world_.localPlayerId) {
            view_.entities.insert(view_.entities.begin(), entity);
        } else {
            view_.entities.push_back(entity);
        }
    }

    view_.resources.clear();
    for (const auto& [cell, resource]: world_.resources) {
        view_.resources.push_back(resource);
    }
    view_.droppedItems = world_.dropped;
    view_.plantedCrops = world_.crops;
    view_.placedFurniture = world_.furniture;
    view_.groundEffects = world_.groundEffects;
    for (const auto& entry: world_.animals) {
        view_.entities.push_back(entry.second);
    }
    // Después de los animales: el mismo orden que EnemyBot::appendEntities.
    for (const auto& entry: world_.enemies) {
        view_.entities.push_back(entry.second.entity);
    }
    // El fuego va encima de los enemigos.
    for (const auto& entry: world_.projectiles) {
        view_.entities.push_back(entry.second);
    }
    const auto local = world_.players.find(world_.localPlayerId);
    if (local != world_.players.end()) {
        view_.playerHealth = local->second.health;
        view_.playerMaxHealth = local->second.maxHealth;
        view_.playerEnergy = local->second.energy;
        view_.playerMaxEnergy = local->second.maxEnergy;
        view_.playerFainted = local->second.fainted;
    }
    interactions_.advance();
    if (!view_.entities.empty()) {
        interactions_.mergePlayer(view_.entities[0]);
    }
    view_.inventory.clear();
    for (const auto& [index, slot]: world_.inventory) {
        view_.inventory.push_back(slot);
    }
    view_.obtained = std::move(world_.obtained);
    world_.obtained.clear();
    view_.giftRequest = std::exchange(world_.giftRequest, std::nullopt);
    view_.worldMapPlayers.clear();
    view_.worldMapPlayers.reserve(world_.worldMapPlayers.size());
    for (const ServerMapPlayer& player: world_.worldMapPlayers) {
        view_.worldMapPlayers.push_back(ViewMapPlayer{
                player.player_id, player.map_id, player.x, player.y, player.appearance,
                player.player_id == world_.localPlayerId, nameFor(player.player_id)});
    }
}

}  // namespace game
