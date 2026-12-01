#include "game/ServerStateMirror.h"

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>

#include "game/GameConstants.h"

namespace game {

ServerStateMirror::ServerStateMirror(RemoteWorld& world, LocalWorldView& view,
                                     const WireTranslator& wire, InteractionStarter& interactions,
                                     const world::CharacterCatalog& characters,
                                     const int toolUseDurationTicks):
        world_(world),
        view_(view),
        wire_(wire),
        interactions_(interactions),
        characters_(characters),
        toolUseDurationTicks_(toolUseDurationTicks) {}

void ServerStateMirror::apply(const ServerMessage& message) {
    if (applyImmediate(message)) {
        return;
    }
    // El lote Reset…SyncEnd se aplica entero de una: el cierre recién ahí
    // limpia y rellena, así nunca se dibuja un estado a medias.
    if (std::holds_alternative<ServerReset>(message)) {
        batch_.clear();
        batch_.push_back(message);
        return;
    }
    if (std::holds_alternative<ServerSyncEnd>(message)) {
        flushBatch();
        return;
    }
    if (!batch_.empty()) {
        // Un lote que no cierra nunca es un servidor roto o malicioso: se
        // descarta y se pide cortar la conexión.
        if (batch_.size() >= kMaxPendingMessages) {
            batch_.clear();
            overflowed_ = true;
            return;
        }
        batch_.push_back(message);
        return;
    }
    applyNow(message);
}

bool ServerStateMirror::applyImmediate(const ServerMessage& message) {
    return std::visit([this](const auto& concrete) { return immediate(concrete); }, message);
}

bool ServerStateMirror::overflowed() const { return overflowed_; }

void ServerStateMirror::applyNow(const ServerMessage& message) {
    std::visit([this](const auto& concrete) { handle(concrete); }, message);
}

void ServerStateMirror::flushBatch() {
    for (const ServerMessage& buffered: batch_) {
        applyNow(buffered);
    }
    pruneToBatch();
    if (pendingDayChanged_) {
        view_.dayChanged = true;
        pendingDayChanged_ = false;
    }
    batch_.clear();
}

void ServerStateMirror::pruneToBatch() {
    // Sin lote no hay estado completo que comparar (SyncEnd suelto).
    if (batch_.empty()) {
        return;
    }
    std::set<uint16_t> liveEnemies;
    std::set<uint8_t> livePlayers;
    std::set<uint16_t> liveProjectiles;
    for (const ServerMessage& message: batch_) {
        if (const auto* status = std::get_if<ServerStatus>(&message)) {
            livePlayers.insert(status->player_id);
        }
        if (const auto* enemy = std::get_if<ServerEnemy>(&message)) {
            liveEnemies.insert(enemy->id);
        } else if (const auto* projectile = std::get_if<ServerProjectile>(&message)) {
            liveProjectiles.insert(projectile->id);
        }
    }
    std::erase_if(world_.enemies,
                  [&liveEnemies](const auto& entry) { return !liveEnemies.count(entry.first); });
    std::erase_if(world_.players,
                  [&livePlayers](const auto& entry) { return !livePlayers.count(entry.first); });
    std::erase_if(world_.projectiles, [&liveProjectiles](const auto& entry) {
        return !liveProjectiles.count(entry.first);
    });
}

bool ServerStateMirror::isIncomingChat(const ServerChat& chat) const {
    return !chat.system && chat.player_id != world_.localPlayerId;
}

bool ServerStateMirror::immediate(const ServerSessionInfo& info) {
    view_.matchCapacity = info.capacity;
    view_.joinCode = info.capacity > 1 ? info.join_code : std::string{};
    return true;
}

bool ServerStateMirror::immediate(const ServerChat& chat) {
    // El chat es un evento, no estado: se aplica ya (fuera del lote).
    view_.addChatLine(ViewChatLine{chat.player_id, chat.system ? std::string{} : chat.characterName,
                                   chat.text,
                                   chat.system ? ChatSender::System : ChatSender::Player});
    if (isIncomingChat(chat)) {
        ++view_.incomingChatVersion;
    }
    return true;
}

bool ServerStateMirror::immediate(const ServerSetCompleted& set) {
    view_.setCompleted = set.set_id;
    return true;
}

bool ServerStateMirror::immediate(const ServerVictory& /*victory*/) {
    view_.victory = true;
    return true;
}

void ServerStateMirror::handle(const ServerWorldPlayers& players) {
    world_.worldMapPlayers = players.players;
}

void ServerStateMirror::handle(const ServerContainerState& container) {
    view_.containerSlots.clear();
    view_.openContainer = container.open ?
                                  std::optional<world::GridCell>{{container.x, container.y}} :
                                  std::nullopt;
    for (const auto& slot: container.inventory_slots) {
        view_.containerSlots.push_back(wire_.inventorySlot(slot));
    }
}

void ServerStateMirror::handle(const ServerPlayerName& name) {
    world_.names[name.player_id] = name.characterName;
}

void ServerStateMirror::handle(const ServerInventoryFull& /*full*/) {
    view_.notices.push_back(ViewNotice{kNoticeInventoryFull});
}

void ServerStateMirror::handle(const ServerPlayerHeld& held) {
    world_.players[held.player_id].carriedContent =
            held.content_id.empty() ? std::nullopt : std::optional<std::string>{held.content_id};
}

void ServerStateMirror::handle(const ServerGiftAccepted& accepted) {
    view_.giftAcceptedPlayers.push_back(accepted.receiver_id);
}

void ServerStateMirror::handle(const ServerReset& /*reset*/) {
    // Cada lote describe el estado completo: lo que no vuelve ya no existe.
    // ServerStatus reescribe a los jugadores presentes; pruneToBatch retira
    // los ausentes al completar el lote.
    world_.resources.clear();
    world_.dropped.clear();
    world_.crops.clear();
    world_.furniture.clear();
    world_.groundEffects.clear();
    world_.inventory.clear();
    view_.communitySets.clear();
    view_.worldMapPlayers.clear();
    world_.worldMapPlayers.clear();
    view_.containerSlots.clear();
    view_.openContainer.reset();
    world_.animals.clear();
    view_.npcPlacements.clear();
    // Enemigos y proyectiles NO se borran acá: cada uno guarda la ventana
    // de animación del último golpe y vaciarla en cada lote (cada 400 ms)
    // la reiniciaría sin parar. Se podan en SyncEnd con lo que el lote no
    // volvió.
}

void ServerStateMirror::handle(const ServerCommunityProgress& progress) {
    ViewCommunitySet set;
    set.setId = progress.set_id;
    set.completed = progress.completed;
    for (const auto& goal: progress.goals) {
        set.goals.push_back({goal.goal_id, goal.current, goal.total, goal.completed});
    }
    const auto existing = std::find_if(
            view_.communitySets.begin(), view_.communitySets.end(),
            [&](const ViewCommunitySet& candidate) { return candidate.setId == set.setId; });
    if (existing == view_.communitySets.end()) {
        view_.communitySets.push_back(std::move(set));
    } else {
        *existing = std::move(set);
    }
}

void ServerStateMirror::handle(const ServerGold& gold) { view_.gold = gold.gold; }

void ServerStateMirror::handle(const ServerNpcPlacement& placement) {
    view_.npcPlacements.push_back(ViewNpcPlacement{placement.id, placement.x, placement.y});
}

void ServerStateMirror::handle(const ServerMapChange& mapChange) { view_.mapId = mapChange.mapId; }

void ServerStateMirror::handle(const ServerMarketOffer& offer) {
    view_.marketOffer = wire_.marketOffer(offer);
}

void ServerStateMirror::handle(const ServerCrop& crop) {
    ViewCrop view{crop.x, crop.y, crop.crop_id, crop.stage};
    if (crop.needs_water) {
        view.indication = world::Indication::ReadyToWater;
    }
    view.interactive = crop.interactive;
    view.quality = wire_.quality(crop.quality);
    world_.crops.push_back(view);
}

void ServerStateMirror::handle(const ServerGroundEffect& ground) {
    world_.groundEffects.push_back(
            ViewGroundEffect{ground.x, ground.y, wire_.groundConsequence(ground.effect)});
}

void ServerStateMirror::handle(const ServerAnimal& animal) {
    const std::optional<world::CreatureKind> kind = wire_.creatureKind(animal.kind);
    if (!kind.has_value()) {
        return;
    }
    ViewEntity entity{kind.value(), animal.x,
                      animal.y,     wire_.direction(animal.direction),
                      false,        world::ActionKind::Idle,
                      std::nullopt};
    entity.id = animal.id;
    entity.interactive = true;
    if (animal.ready_to_milk) {
        entity.indication = world::Indication::ReadyToMilk;
    }
    world_.animals[animal.id] = entity;
}

void ServerStateMirror::handle(const ServerEnemy& enemy) {
    const std::optional<world::CreatureKind> kind = wire_.creatureKind(enemy.kind);
    if (!kind.has_value()) {
        return;
    }
    RemoteEnemy& remote = world_.enemies[enemy.id];
    ViewEntity& entity = remote.entity;
    entity.id = enemy.id;
    entity.kind = kind.value();
    entity.cellX = enemy.x;
    entity.cellY = enemy.y;
    entity.facing = wire_.direction(enemy.direction);
    entity.interactive = false;
    // El paso lo deriva ViewMotion de la interpolación por id (como los animales).
    entity.moving = false;
    // La ventana de la acción arranca en el flanco (cambio); recibir Idle no
    // corta una ventana en curso.
    const bool flank = enemy.action != remote.lastReceived;
    remote.lastReceived = enemy.action;
    if (enemy.health == 0) {
        entity.action = world::ActionKind::Death;
        remote.actionRemaining = 0;
        return;
    }
    if (entity.action == world::ActionKind::Death) {
        entity.action = world::ActionKind::Idle;  // revivió
    }
    const world::ActionKind action = wire_.enemyAction(enemy.action);
    const int ticks = characters_.dataFor(kind.value()).actionCycleTicks(action);
    // Reabre la ventana si hubo flanco O si la anterior ya cerró (evita que
    // un lastReceived stale bloquee el re-golpe).
    if (enemy.action != EnemyAction::Idle && ticks > 0 && (flank || remote.actionRemaining == 0)) {
        entity.action = action;
        remote.actionRemaining = ticks;
    }
}

void ServerStateMirror::handle(const ServerProjectile& projectile) {
    const std::optional<world::CreatureKind> kind = wire_.creatureKind(projectile.kind);
    if (!kind.has_value()) {
        return;
    }
    // Sin IA ni ventana de acción: la celda y la dirección que fija el
    // server.
    ViewEntity entity{kind.value(), projectile.x,
                      projectile.y, wire_.direction(projectile.direction),
                      false,        world::ActionKind::Idle,
                      std::nullopt};
    entity.id = projectile.id;
    entity.interactive = false;
    world_.projectiles[projectile.id] = entity;
}

void ServerStateMirror::handle(const ServerLeave& leave) {
    world_.players.erase(leave.player_id);
    // El nombre se va con el jugador (el local nunca recibe su Leave).
    if (leave.player_id != world_.localPlayerId) {
        world_.names.erase(leave.player_id);
    }
}

void ServerStateMirror::handle(const ServerStatus& status) {
    RemotePlayer& player = world_.players[status.player_id];
    player.moving = player.cellX != status.x || player.cellY != status.y;
    player.cellX = status.x;
    player.cellY = status.y;
    player.facing = wire_.direction(status.direction);
    player.appearance = status.appearance;
    // Flanco de vida: el golpe que bajó la vida titila (ventana de la
    // animación de daño); la vida en 0 es el desmayo y se queda hasta que
    // el health vuelva (amanecer); subir la vida corta cualquier reacción
    // (y un joiner con la vida ya completa no arranca en reaction de nadie).
    const int previousHealth = player.health;
    const bool previousFainted = player.fainted;
    player.health = status.health;
    player.maxHealth = status.max_health;
    player.energy = status.energy;
    player.maxEnergy = status.max_energy;
    player.fainted = (status.fainted != 0) || status.health == 0;
    if (status.health == 0 || player.fainted) {
        player.reaction = world::ActionKind::Faint;
        player.reactionRemaining = 0;
    } else if (previousFainted || status.health > previousHealth) {
        // Despertó o revivió: limpia el desmayo (y el daño no cuenta).
        player.reaction = world::ActionKind::Idle;
        player.reactionRemaining = 0;
    } else if (status.health < previousHealth) {
        player.reaction = world::ActionKind::Damage;
        player.reactionRemaining = characters_.dataFor(world::CreatureKind::Player)
                                           .actionCycleTicks(world::ActionKind::Damage);
    }
}

void ServerStateMirror::handle(const ServerSleep& sleep) {
    view_.sleep = ViewSleep{sleep.sleeping, sleep.total};
}

void ServerStateMirror::handle(const ServerDayEnd& /*dayEnd*/) { view_.dayEnded = true; }

void ServerStateMirror::handle(const ServerDay& /*day*/) {
    // El nuevo día se presenta con su mapa y sus posiciones completos.
    pendingDayChanged_ = true;
}

void ServerStateMirror::handle(const ServerSleepingPlayers& sleepers) {
    world_.sleepers = sleepers.players;
}

void ServerStateMirror::handle(const ServerClock& clock) {
    view_.dayNumber = clock.day;
    view_.clockMinutes = clock.minutes;
}

void ServerStateMirror::handle(const ServerResourceHit& hit) {
    view_.resourceHits.push_back(ViewResourceHit{hit.x, hit.y, hit.destroyed});
}

void ServerStateMirror::handle(const ServerResource& resource) {
    // El contentId viaja tal cual: el vocabulario es abierto y lo resuelve
    // resources.toml en el draw (un id sin sección no se dibuja, igual que
    // un ítem sin visual en ObjectPicker).
    world_.resources[{resource.x, resource.y}] = ViewResource{
            resource.content_id, resource.x, resource.y, wire_.resourceState(resource.damage)};
}

void ServerStateMirror::handle(const ServerFurniture& furniture) {
    ViewFurniture piece{
            furniture.content_id,  furniture.x,
            furniture.y,           {furniture.footprint_columns, furniture.footprint_rows},
            furniture.interactive, static_cast<world::FurnitureFacing>(furniture.facing),
            furniture.open};
    if (furniture.side_footprint_columns > 0 && furniture.side_footprint_rows > 0) {
        piece.sideFootprint =
                world::GridSpan{furniture.side_footprint_columns, furniture.side_footprint_rows};
    }
    world_.furniture.push_back(std::move(piece));
}

void ServerStateMirror::handle(const ServerDropped& dropped) {
    world_.dropped.push_back(
            ViewDroppedItem{dropped.content_id, dropped.x, dropped.y, dropped.interactive});
}

void ServerStateMirror::handle(const ServerInventorySlot& slot) {
    if (slot.count == 0) {
        world_.inventory.erase(slot.slot);
    } else {
        world_.inventory[slot.slot] = wire_.inventorySlot(slot);
    }
}

void ServerStateMirror::handle(const ServerObtained& obtained) {
    // Solo animar recogidas que el servidor haya aceptado.
    interactions_.onObtained(obtained.content_id);
    // El evento de obtención viaja por content_id (vocabulario genérico):
    // la vista lo refleja tal cual.
    world_.obtained.push_back(ViewObtained{obtained.content_id});
}

void ServerStateMirror::handle(const ServerGiftRequest& gift) {
    // Pedido de regalo: evento (no estado), como Obtained. Lo consume
    // PlaySession en el mismo tick y contesta con GiftResponseMessage.
    // shortcut: si llegan dos pedidos en el mismo tick pisa el anterior (el
    // primer emisor queda esperando); pasar a cola cuando dos regalos
    // simultáneos dejen de ser un caso raro.
    world_.giftRequest = ViewGiftRequest{gift.sender_id, gift.characterName};
}

void ServerStateMirror::handle(const ServerGiftAnswered& /*answered*/) {
    // El receptor contestó: PlaySession cierra su popup de espera.
    view_.giftAnswered = true;
}

void ServerStateMirror::handle(const ServerToolUsed& used) {
    const auto it = world_.players.find(used.player_id);
    if (it != world_.players.end()) {
        it->second.toolUseRemaining = toolUseDurationTicks_;
        it->second.activeTool = wire_.toolKind(used.content_id);
    }
}

}  // namespace game
