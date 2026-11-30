#include "game/NetworkGameClient.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <variant>

#include <sys/socket.h>

#include "game/GameConstants.h"
#include "game/FurnitureKey.h"
#include "world/ConfigError.h"
#include "world/ContentIds.h"
#include "world/CreatureCatalog.h"
#include "world/ResourceCatalog.h"

namespace game {

namespace {

// Acción del enemigo (protocolo) -> acción que anima el cliente.
world::ActionKind actionKindFor(const EnemyAction action) {
    static const std::map<EnemyAction, world::ActionKind> actions = {
            {EnemyAction::Idle, world::ActionKind::Idle},
            {EnemyAction::Attack, world::ActionKind::Attack},
            {EnemyAction::Damage, world::ActionKind::Damage},
    };
    return actions.at(action);
}

}  // namespace

NetworkGameClient::NetworkGameClient(Socket&& socket, int toolUseDurationTicks,
                                     const world::CharacterCatalog& characters,
                                     const std::string& localCharacterName):
        socket_(std::move(socket)),
        sender_(socket_),
        receiver_(socket_),
        clientSender_(sender_, commands_),
        clientReceiver_(receiver_, messages_),
        localPlayerId_(0),
        toolUseDurationTicks_(toolUseDurationTicks > 0 ? toolUseDurationTicks : 1),
        characters_(&characters),
        resourceStates_{{ResourceDamage::Intact, world::ResourceState::Intact},
                        {ResourceDamage::Cracked, world::ResourceState::Cracked},
                        {ResourceDamage::Broken, world::ResourceState::Broken}},
        creatureKinds_{{"chicken", world::CreatureKind::Chicken},
                       {"cow", world::CreatureKind::Cow},
                       {"skeleton", world::CreatureKind::Skeleton},
                       {"orc", world::CreatureKind::Orc},
                       {"vampire", world::CreatureKind::Vampire},
                       // La vampira no tiene hoja propia: se dibuja como el vampiro.
                       {"vampiress", world::CreatureKind::Vampire},
                       {"skull", world::CreatureKind::Skull},
                       {"skull_fire", world::CreatureKind::SkullFire},
                       {"skull_fire_green", world::CreatureKind::SkullFireGreen}},
        marketSides_{{ServerMarketSide::Sells, world::MarketSide::Sells},
                     {ServerMarketSide::Buys, world::MarketSide::Buys}} {
    const auto welcome = receiver_.receive_welcome();
    localPlayerId_ = welcome.player_id;
    worldName_ = welcome.worldName;
    names_[localPlayerId_] = localCharacterName;
    receiveInitialState();
    clientSender_.start();
    clientReceiver_.start();
}

void NetworkGameClient::receiveInitialState() {
    bool inBatch = false;
    for (;;) {
        ServerMessage message = receiver_.receive_server_message();
        if (std::holds_alternative<ServerReset>(message)) {
            inBatch = true;
            initialMapId_.clear();
        }
        if (inBatch) {
            if (const auto* map = std::get_if<ServerMapChange>(&message)) {
                initialMapId_ = map->mapId;
            }
        }
        const bool complete = inBatch && std::holds_alternative<ServerSyncEnd>(message);
        // El primer update aplica también los eventos previos al lote
        // (por ejemplo DayEnd al unirse durante el despertar).
        if (!messages_.try_push(std::move(message))) {
            throw std::runtime_error("Estado inicial demasiado grande.");
        }
        if (complete) {
            if (initialMapId_.empty()) {
                throw world::ConfigError(world::ConfigErrorKind::MissingStructure, "mapId");
            }
            return;
        }
    }
}

NetworkGameClient::~NetworkGameClient() {
    disconnect();
    clientSender_.join();
    clientReceiver_.join();
}

world::ResourceState NetworkGameClient::resourceStateFor(ResourceDamage damage) const {
    const auto it = resourceStates_.find(damage);
    return it != resourceStates_.end() ? it->second : world::ResourceState::Intact;
}

std::optional<world::ItemKind> NetworkGameClient::toolKindFor(const std::string& contentId) const {
    return contentIds_.itemKindFor(contentId);
}

std::optional<world::CreatureKind> NetworkGameClient::creatureKindFor(
        const std::string& kind) const {
    const auto it = creatureKinds_.find(kind);
    return it != creatureKinds_.end() ? std::optional<world::CreatureKind>(it->second)
                                      : std::nullopt;
}

void NetworkGameClient::disconnect() {
    disconnected_ = true;
    clientSender_.stop();
    clientReceiver_.stop();
    commands_.close();
    messages_.close();
    try { socket_.shutdown(SHUT_RDWR); } catch (const std::exception&) {}
}

void NetworkGameClient::sendCommand(const protocol::ClientMessage& message) {
    if (disconnected_) return;
    try {
        if (!commands_.try_push(message)) disconnect();
    } catch (const ClosedQueue&) {
        disconnect();
    }
}

void NetworkGameClient::sendChat(const std::string& text) {
    // El servidor reparte el mensaje (broadcast o privado) y lo devuelve en un
    // ServerChat: no hacemos eco local para no verlo dos veces.
    sendCommand(protocol::ChatMessage{text});
}

void NetworkGameClient::receiveChat(const std::uint8_t playerId,
                                    const std::string& characterName,
                                    const std::string& text) {
    view_.addChatLine(ViewChatLine{playerId, characterName, text});
}

void NetworkGameClient::startMilking() {
    const auto player = players_.find(localPlayerId_);
    if (session_.active() || player == players_.end()) {
        return;
    }
    const RemotePlayer& self = player->second;
    for (const auto& [id, animal]: animals_) {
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
                       characters_->dataFor(world::CreatureKind::Player));
        return;
    }
}

void NetworkGameClient::startPickup() {
    if (session_.active()) {
        return;  // ya hay una interacción abierta (el ordeño va primero)
    }
    const auto player = players_.find(localPlayerId_);
    if (player == players_.end()) {
        return;
    }
    const RemotePlayer& self = player->second;
    // Abre la animación de recogida sobre el contenido de una celda.
    const auto startAt = [&](const std::string& contentId, const int cellX, const int cellY,
                             const int targetId) {
        InteractionTarget target;
        target.action = world::ActionKind::Pickup;
        target.cycles = kPickupCycles;
        // La recompensa la entrega el servidor (ServerObtained + el slot), por
        // eso esta sesión no llama mergeRewards: acá solo se anima.
        target.reward = contentId;
        target.heldContent = contentId;
        target.targetId = targetId;
        target.cellX = cellX;
        target.cellY = cellY;
        session_.start(target, self.cellX, self.cellY,
                       characters_->dataFor(world::CreatureKind::Player));
    };
    // Mismo orden que World::take_item: las 8 vecinas fila por fila y, en cada
    // una, primero el ítem del piso y después el cultivo listo.
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const int cellX = self.cellX + dx;
            const int cellY = self.cellY + dy;
            for (std::size_t i = 0; i < dropped_.size(); ++i) {
                const ViewDroppedItem& item = dropped_[i];
                if (item.interactive && item.cellX == cellX && item.cellY == cellY) {
                    startAt(item.contentId, cellX, cellY, static_cast<int>(i));
                    return;
                }
            }
            for (const ViewCrop& crop: crops_) {
                if (crop.interactive && crop.cellX == cellX && crop.cellY == cellY) {
                    startAt(crop.cropId, cellX, cellY, -1);  // los cultivos no usan targetId
                    return;
                }
            }
        }
    }
}

bool NetworkGameClient::isIncomingChat(const ServerChat& chat) const {
    return !chat.system && chat.player_id != localPlayerId_;
}

world::CropQuality NetworkGameClient::qualityFor(const uint8_t q) const {
    // El protocolo manda 1..5 (BASE..PERFECT), alineado con CropQuality
    // (enum 0..4). Guard: 0 o fuera de rango -> Base.
    if (q >= 1 && q <= 5) {
        return static_cast<world::CropQuality>(q - 1);
    }
    return world::CropQuality::Base;
}

void NetworkGameClient::apply(const ServerMessage& message) {
    if (const auto* session = std::get_if<ServerSessionInfo>(&message)) {
        view_.matchCapacity = session->capacity;
        view_.joinCode = session->capacity > 1 ? session->join_code : std::string{};
        return;
    }
    // El chat es un evento, no estado: se aplica ya (fuera del lote).
    if (const auto* chat = std::get_if<ServerChat>(&message)) {
        receiveChat(chat->player_id,
                    chat->system ? std::string("Servidor") : chat->characterName,
                    chat->text);
        if (isIncomingChat(*chat)) {
            ++view_.incomingChatVersion;
        }
        return;
    }
    if (const auto* set = std::get_if<ServerSetCompleted>(&message)) {
        view_.setCompleted = set->set_id;
        return;
    }
    if (std::holds_alternative<ServerVictory>(message)) {
        view_.victory = true;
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
        for (const ServerMessage& buffered: batch_) {
            applyNow(buffered);
        }
        pruneToBatch();
        if (pendingDayChanged_) {
            view_.dayChanged = true;
            pendingDayChanged_ = false;
        }
        batch_.clear();
        return;
    }
    if (!batch_.empty()) {
        if (batch_.size() >= kMaxPendingMessages) {
            batch_.clear();
            disconnect();
            return;
        }
        batch_.push_back(message);
        return;
    }
    applyNow(message);
}

void NetworkGameClient::applyNow(const ServerMessage& message) {
    if (const auto* players = std::get_if<ServerWorldPlayers>(&message)) {
        worldMapPlayers_ = players->players;
        return;
    }
    if (const auto* container = std::get_if<ServerContainerState>(&message)) {
        view_.containerSlots.clear();
        view_.openContainer = container->open ?
                std::optional<world::GridCell>{{container->x, container->y}} : std::nullopt;
        for (const auto& slot: container->inventory_slots) {
            view_.containerSlots.push_back(inventorySlotFor(slot));
        }
        return;
    }
    if (const auto* name = std::get_if<ServerPlayerName>(&message)) {
        names_[name->player_id] = name->characterName;
        return;
    }
    if (std::holds_alternative<ServerInventoryFull>(message)) {
        view_.notices.push_back(ViewNotice{kNoticeInventoryFull});
        return;
    }
    if (const auto* held = std::get_if<ServerPlayerHeld>(&message)) {
        players_[held->player_id].carriedContent = held->content_id.empty()
                ? std::nullopt : std::optional<std::string>{held->content_id};
        return;
    }
    if (const auto* accepted = std::get_if<ServerGiftAccepted>(&message)) {
        view_.giftAcceptedPlayers.push_back(accepted->receiver_id);
        return;
    }
    if (std::holds_alternative<ServerReset>(message)) {
        // Cada lote describe el estado completo: lo que no vuelve ya no existe.
        // ServerStatus reescribe a los jugadores presentes; pruneToBatch
        // retira los ausentes al completar el lote.
        resources_.clear();
        dropped_.clear();
        crops_.clear();
        furniture_.clear();
        groundEffects_.clear();
        inventory_.clear();
        view_.communitySets.clear();
        view_.worldMapPlayers.clear();
        worldMapPlayers_.clear();
        view_.containerSlots.clear();
        view_.openContainer.reset();
        animals_.clear();
        view_.npcPlacements.clear();
        // enemigos_ y projectiles_ NO se borran acá: cada uno guarda la
        // ventana de animación del último golpe y vaciarla en cada lote
        // (cada 400 ms) la reiniciaría sin parar. Se podan en SyncEnd con
        // lo que el lote no volvió.
        return;
    }
    if (const auto* progress = std::get_if<ServerCommunityProgress>(&message)) {
        ViewCommunitySet set;
        set.setId = progress->set_id;
        set.completed = progress->completed;
        for (const auto& goal: progress->goals) {
            set.goals.push_back({goal.goal_id, goal.current, goal.total, goal.completed});
        }
        const auto existing = std::find_if(view_.communitySets.begin(), view_.communitySets.end(),
                [&](const ViewCommunitySet& candidate) { return candidate.setId == set.setId; });
        if (existing == view_.communitySets.end()) view_.communitySets.push_back(std::move(set));
        else *existing = std::move(set);
        return;
    }
    if (const auto* gold = std::get_if<ServerGold>(&message)) {
        view_.gold = gold->gold;
        return;
    }
    if (const auto* placement = std::get_if<ServerNpcPlacement>(&message)) {
        view_.npcPlacements.push_back(ViewNpcPlacement{
                placement->id, placement->x, placement->y});
        return;
    }
    if (const auto* mapChange = std::get_if<ServerMapChange>(&message)) {
        view_.mapId = mapChange->mapId;
        return;
    }
    if (const auto* offer = std::get_if<ServerMarketOffer>(&message)) {
        world::MarketOffer marketOffer;
        marketOffer.merchantId = offer->merchant_id;
        for (const ServerMarketEntry& entry: offer->entries) {
            world::MarketEntry marketEntry;
            marketEntry.contentId = entry.content_id;
            marketEntry.label = entry.label;
            marketEntry.side = marketSides_.at(entry.side);
            marketEntry.price = entry.has_price
                    ? std::optional<int>(entry.price)
                    : std::nullopt;
            if (entry.quality != 0) {
                marketEntry.quality = static_cast<world::CropQuality>(entry.quality - 1);
            }
            marketOffer.entries.push_back(std::move(marketEntry));
        }
        view_.marketOffer = std::move(marketOffer);
        return;
    }
    if (const auto* crop = std::get_if<ServerCrop>(&message)) {
        ViewCrop view{crop->x, crop->y, crop->crop_id, crop->stage};
        if (crop->needs_water) {
            view.indication = world::Indication::ReadyToWater;
        }
        view.interactive = crop->interactive;
        // Calidad 1..5 (BASE..PERFECT) del decoder -> el orden de
        // world::CropQuality (0..4); es el mismo que qualities de crops.toml.
        view.quality = qualityFor(crop->quality);
        crops_.push_back(view);
        return;
    }
    if (const auto* ground = std::get_if<ServerGroundEffect>(&message)) {
        // La traducción es una fila por consecuencia; Blood es el charco
        // de sangre que manda el server (la vampira revive de ahí).
        const world::GroundConsequence consequence =
                ground->effect == GroundEffect::Watered
                        ? world::GroundConsequence::Watered
                        : ground->effect == GroundEffect::Blood
                                  ? world::GroundConsequence::Blood
                                  : world::GroundConsequence::Dug;
        groundEffects_.push_back(
                ViewGroundEffect{ground->x, ground->y, consequence});
        return;
    }
    if (const auto* animal = std::get_if<ServerAnimal>(&message)) {
        const std::optional<world::CreatureKind> kind = creatureKindFor(animal->kind);
        if (kind.has_value()) {
            ViewEntity entity{kind.value(), animal->x,
                              animal->y,    world::viewDirectionFrom(animal->direction),
                              false,        world::ActionKind::Idle,
                              std::nullopt};
            entity.id = animal->id;
            entity.interactive = true;
            if (animal->ready_to_milk) {
                entity.indication = world::Indication::ReadyToMilk;
            }
            animals_[animal->id] = entity;
        }
        return;
    }
    if (const auto* enemy = std::get_if<ServerEnemy>(&message)) {
        const std::optional<world::CreatureKind> kind = creatureKindFor(enemy->kind);
        if (kind.has_value()) {
            RemoteEnemy& remote = enemies_[enemy->id];
            ViewEntity& entity = remote.entity;
            entity.id = enemy->id;
            entity.kind = kind.value();
            entity.cellX = enemy->x;
            entity.cellY = enemy->y;
            entity.facing = world::viewDirectionFrom(enemy->direction);
            entity.interactive = false;
            // El paso lo deriva ViewMotion de la interpolación por id (como los animales).
            entity.moving = false;
            // La ventana de la acción arranca en el flanco (cambio); recibir
            // Idle no corta una ventana en curso.
            const bool flank = enemy->action != remote.lastReceived;
            remote.lastReceived = enemy->action;
            if (enemy->health == 0) {
                entity.action = world::ActionKind::Death;
                remote.actionRemaining = 0;
            } else {
                if (entity.action == world::ActionKind::Death) {
                    entity.action = world::ActionKind::Idle;  // revivió
                }
                const world::ActionKind action = actionKindFor(enemy->action);
                const int ticks = characters_->dataFor(kind.value()).actionCycleTicks(action);
                // Reabre la ventana si hubo flanco O si la anterior ya cerró
                // (evita que un lastReceived stale bloquee el re-golpe).
                if (enemy->action != EnemyAction::Idle && ticks > 0 &&
                    (flank || remote.actionRemaining == 0)) {
                    entity.action = action;
                    remote.actionRemaining = ticks;
                }
            }
        }
        return;
    }
    if (const auto* projectile = std::get_if<ServerProjectile>(&message)) {
        const std::optional<world::CreatureKind> kind = creatureKindFor(projectile->kind);
        if (kind.has_value()) {
            // Sin IA ni ventana de acción: la celda y la dirección que fija el
            // server, como en EnemyBot::appendEntities.
            ViewEntity entity{kind.value(), projectile->x, projectile->y,
                              world::viewDirectionFrom(projectile->direction), false,
                              world::ActionKind::Idle, std::nullopt};
            entity.id = projectile->id;
            entity.interactive = false;
            projectiles_[projectile->id] = entity;
        }
        return;
    }
    if (const auto* leave = std::get_if<ServerLeave>(&message)) {
        players_.erase(leave->player_id);
        // El nombre se va con el jugador (el local nunca recibe su Leave).
        if (leave->player_id != localPlayerId_) {
            names_.erase(leave->player_id);
        }
        return;
    }
    if (const auto* status = std::get_if<ServerStatus>(&message)) {
        RemotePlayer& player = players_[status->player_id];
        player.moving = player.cellX != status->x || player.cellY != status->y;
        player.cellX = status->x;
        player.cellY = status->y;
        player.facing = world::viewDirectionFrom(status->direction);
        player.appearance = status->appearance;
        // Flanco de vida: el golpe que bajó la vida titila (ventana de
        // la animación de daño); la vida en 0 es el desmayo y se queda
        // hasta que el health vuelva (amanecer); subir la vida corta
        // cualquier reacción (y un joiner con la vida ya completa no
        // arranca en reaction de nadie).
        const int previousHealth = player.health;
        const bool previousFainted = player.fainted;
        player.health = status->health;
        player.maxHealth = status->max_health;
        player.energy = status->energy;
        player.maxEnergy = status->max_energy;
        player.fainted = (status->fainted != 0) || status->health == 0;
        if (status->health == 0 || player.fainted) {
            player.reaction = world::ActionKind::Faint;
            player.reactionRemaining = 0;
        } else if (previousFainted || status->health > previousHealth) {
            // Despertó o revivió: limpia el desmayo (y el daño no cuenta).
            player.reaction = world::ActionKind::Idle;
            player.reactionRemaining = 0;
        } else if (status->health < previousHealth) {
            player.reaction = world::ActionKind::Damage;
            player.reactionRemaining = characters_->dataFor(world::CreatureKind::Player)
                                              .actionCycleTicks(world::ActionKind::Damage);
        }
        return;
    }
    if (const auto* sleep = std::get_if<ServerSleep>(&message)) {
        view_.sleep = ViewSleep{sleep->sleeping, sleep->total};
        return;
    }
    if (std::holds_alternative<ServerDayEnd>(message)) {
        view_.dayEnded = true;
        return;
    }
    if (std::holds_alternative<ServerDay>(message)) {
        // El nuevo día se presenta con su mapa y sus posiciones completos.
        pendingDayChanged_ = true;
        return;
    }
    if (const auto* sleepers = std::get_if<ServerSleepingPlayers>(&message)) {
        sleepers_ = sleepers->players;
        return;
    }
    if (const auto* clock = std::get_if<ServerClock>(&message)) {
        view_.dayNumber = clock->day;
        view_.clockMinutes = clock->minutes;
        return;
    }
    if (const auto* hit = std::get_if<ServerResourceHit>(&message)) {
        view_.resourceHits.push_back(ViewResourceHit{hit->x, hit->y, hit->destroyed});
        return;
    }
    if (const auto* resource = std::get_if<ServerResource>(&message)) {
        // El contentId viaja tal cual: el vocabulario es abierto y lo
        // resuelve resources.toml en el draw (un id sin sección no se
        // dibuja, igual que un ítem sin visual en ObjectPicker).
        resources_[{resource->x, resource->y}] = ViewResource{
                resource->content_id, resource->x, resource->y,
                resourceStateFor(resource->damage)};
        return;
    }
    if (const auto* furniture = std::get_if<ServerFurniture>(&message)) {
        ViewFurniture piece{furniture->content_id, furniture->x, furniture->y,
                            {furniture->footprint_columns, furniture->footprint_rows}, furniture->interactive,
                            static_cast<world::FurnitureFacing>(furniture->facing), furniture->open};
        if (furniture->side_footprint_columns > 0 && furniture->side_footprint_rows > 0) {
            piece.sideFootprint = world::GridSpan{
                    furniture->side_footprint_columns, furniture->side_footprint_rows};
        }
        furniture_.push_back(std::move(piece));
        return;
    }
    if (const auto* dropped = std::get_if<ServerDropped>(&message)) {
        const ServerDropped& drop = *dropped;
        dropped_.push_back(ViewDroppedItem{drop.content_id, drop.x, drop.y, drop.interactive});
        return;
    }
    if (const auto* slot = std::get_if<ServerInventorySlot>(&message)) {
        if (slot->count == 0) {
            inventory_.erase(slot->slot);
        } else {
            inventory_[slot->slot] =
                    inventorySlotFor(*slot);
        }
        return;
    }
    if (const auto* obtained = std::get_if<ServerObtained>(&message)) {
        // Solo animar recogidas que el servidor haya aceptado.
        if (obtained->content_id == "milk") {
            startMilking();
        } else if (obtained->content_id == "egg" || obtained->content_id == "strawberry" ||
                   obtained->content_id == "onion" || obtained->content_id == "potato" ||
                   obtained->content_id == "pumpkin") {
            startPickup();
        }
        // El evento de obtención viaja por content_id (vocabulario
        // genérico): el view lo refleja tal cual.
        obtained_.push_back(ViewObtained{obtained->content_id});
        return;
    }
    if (const auto* gift = std::get_if<ServerGiftRequest>(&message)) {
        // Pedido de regalo: evento (no estado), como Obtained. Lo consume
        // PlaySession en el mismo tick y contesta con GiftResponseMessage.
        // shortcut: si llegan dos pedidos en el mismo tick pisa el anterior
        // (el primer emisor queda esperando); pasar a cola cuando dos
        // regalos simultáneos dejen de ser un caso raro.
        giftRequest_ = ViewGiftRequest{gift->sender_id, gift->characterName};
        return;
    }
    if (std::holds_alternative<ServerGiftAnswered>(message)) {
        // El receptor contestó: PlaySession cierra su popup de espera.
        view_.giftAnswered = true;
        return;
    }
    if (const auto* used = std::get_if<ServerToolUsed>(&message)) {
        const auto it = players_.find(used->player_id);
        if (it != players_.end()) {
            it->second.toolUseRemaining = toolUseDurationTicks_;
            it->second.activeTool = toolKindFor(used->content_id);
        }
    }
}

void NetworkGameClient::pruneToBatch() {
    // Sin lote no hay estado completo que comparar (SyncEnd suelto).
    if (this->batch_.empty()) {
        return;
    }
    std::set<uint16_t> live_enemies;
    std::set<uint8_t> live_players;
    std::set<uint16_t> live_projectiles;
    for (const ServerMessage& message: this->batch_) {
        if (const auto* status = std::get_if<ServerStatus>(&message)) {
            live_players.insert(status->player_id);
        }
        if (const auto* enemy = std::get_if<ServerEnemy>(&message)) {
            live_enemies.insert(enemy->id);
        } else if (const auto* projectile = std::get_if<ServerProjectile>(&message)) {
            live_projectiles.insert(projectile->id);
        }
    }
    std::erase_if(this->enemies_,
                  [&live_enemies](const auto& entry) { return !live_enemies.count(entry.first); });
    std::erase_if(this->players_,
                  [&live_players](const auto& entry) { return !live_players.count(entry.first); });
    std::erase_if(this->projectiles_, [&live_projectiles](const auto& entry) {
        return !live_projectiles.count(entry.first);
    });
}

void NetworkGameClient::update(int) {
    view_.notices.clear();
    view_.giftAcceptedPlayers.clear();
    view_.resourceHits.clear();
    view_.dayEnded = false;
    view_.dayChanged = false;
    view_.giftAnswered = false;
    view_.setCompleted = 0;
    view_.victory = false;
    view_.marketOffer.reset();
    for (auto& entry: players_) {
        entry.second.moving = false;
    }

    // La ventana de la acción dura N frames: se decrementa antes de aplicar
    // el lote nuevo, así una ventana recién abierta no pierde un frame.
    for (auto& entry: enemies_) {
        RemoteEnemy& remote = entry.second;
        if (remote.actionRemaining > 0 && --remote.actionRemaining == 0 &&
            remote.entity.action != world::ActionKind::Death) {
            remote.entity.action = world::ActionKind::Idle;
        }
    }

    ServerMessage message = ServerLeave{0};
    for (std::size_t processed = 0; processed < kMessagesPerUpdate; ++processed) {
        try {
            if (!messages_.try_pop(message)) break;
        } catch (const ClosedQueue&) { break; }
        apply(message);
    }

    // La entidad 0 es siempre el jugador local (la vista lo asume).
    view_.entities.clear();
    for (auto& [id, player]: players_) {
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
        entity.sleeping = std::find(sleepers_.begin(), sleepers_.end(), id) != sleepers_.end();
        entity.id = id;
        entity.appearance = player.appearance;
        entity.carriedContent = player.carriedContent;
        entity.displayName = nameFor(id);
        if (usingTool) {
            entity.action = world::ActionKind::UseTool;
            entity.activeTool = player.activeTool;
        }
        // La reacción al daño manda sobre el golpe en curso: el desmayo
        // sobre todo (terminal hasta que la vida vuelva), la titilación
        // solo mientras dura su ventana.
        if (player.reaction == world::ActionKind::Faint) {
            entity.action = world::ActionKind::Faint;
            entity.facing = world::Direction::Front;
            // Muerte o desmayo: las Z aparecen una vez sobre el jugador y
            // se van solas (hide_at_end); al despertar la indicación se quita.
            entity.indication = world::Indication::NoEnergy;
        } else if (player.reaction == world::ActionKind::Damage &&
                   player.reactionRemaining > 0) {
            entity.action = world::ActionKind::Damage;
        }
        if (id == localPlayerId_) {
            view_.entities.insert(view_.entities.begin(), entity);
        } else {
            view_.entities.push_back(entity);
        }
    }

    view_.resources.clear();
    for (const auto& [cell, resource]: resources_) {
        view_.resources.push_back(resource);
    }
    view_.droppedItems = dropped_;
    view_.plantedCrops = crops_;
    view_.placedFurniture = furniture_;
    view_.groundEffects = groundEffects_;
    for (const auto& entry: animals_) {
        view_.entities.push_back(entry.second);
    }
    // Después de los animales: el mismo orden que EnemyBot::appendEntities.
    for (const auto& entry: enemies_) {
        view_.entities.push_back(entry.second.entity);
    }
    // El fuego va encima de los enemigos.
    for (const auto& entry: projectiles_) {
        view_.entities.push_back(entry.second);
    }
    const auto localIt = players_.find(localPlayerId_);
    if (localIt != players_.end()) {
        view_.playerHealth = localIt->second.health;
        view_.playerMaxHealth = localIt->second.maxHealth;
        view_.playerEnergy = localIt->second.energy;
        view_.playerMaxEnergy = localIt->second.maxEnergy;
        view_.playerFainted = localIt->second.fainted;
    }
    session_.advance();
    if (!view_.entities.empty()) {
        session_.mergePlayer(view_.entities[0]);
    }
    view_.inventory.clear();
    for (const auto& [index, slot]: inventory_) {
        view_.inventory.push_back(slot);
    }
    view_.obtained = std::move(obtained_);
    obtained_.clear();
    view_.giftRequest = std::exchange(giftRequest_, std::nullopt);
    view_.worldMapPlayers.clear();
    view_.worldMapPlayers.reserve(worldMapPlayers_.size());
    for (const ServerMapPlayer& player: worldMapPlayers_) {
        view_.worldMapPlayers.push_back(ViewMapPlayer{
                player.player_id, player.map_id, player.x, player.y,
                player.appearance, player.player_id == localPlayerId_,
                nameFor(player.player_id)});
    }
}

std::string NetworkGameClient::nameFor(const uint8_t playerId) const {
    const auto name = names_.find(playerId);
    return name != names_.end() ? name->second : std::string{};
}

const LocalWorldView& NetworkGameClient::worldState() const { return view_; }

const std::string& NetworkGameClient::worldName() const { return worldName_; }

const std::string& NetworkGameClient::initialMapId() const { return initialMapId_; }

bool NetworkGameClient::connected() const {
    return !disconnected_ && !clientSender_.failed() && !clientReceiver_.failed();
}


void NetworkGameClient::donateToCommunityCenter(uint8_t setId) {
    sendCommand(protocol::DonateCommunityMessage{setId});
}

void NetworkGameClient::requestDiscard(const InventoryDiscard& discard) {
    if (discard.slot < 0 || discard.slot > 255 || discard.amount <= 0 || discard.amount > 255) return;
    sendCommand(protocol::DiscardMessage{static_cast<uint8_t>(discard.slot),
                                            static_cast<uint8_t>(discard.amount)});
}
void NetworkGameClient::requestPlace(const FurniturePlacement& placement) {
    if (placement.slot < 0 || placement.slot > 255 || placement.cell.column < 0 ||
        placement.cell.column > 65535 || placement.cell.row < 0 || placement.cell.row > 65535) return;
    sendCommand(protocol::PlaceFurnitureMessage{
            static_cast<uint16_t>(placement.cell.column), static_cast<uint16_t>(placement.cell.row),
            static_cast<uint8_t>(placement.slot), static_cast<uint8_t>(placement.facing)});
}
void NetworkGameClient::requestGrab(const FurnitureGrab& grab) {
    if (grab.cell.column < 0 || grab.cell.column > 65535 || grab.cell.row < 0 || grab.cell.row > 65535) return;
    sendCommand(protocol::GrabFurnitureMessage{static_cast<uint16_t>(grab.cell.column),
                                                 static_cast<uint16_t>(grab.cell.row)});
}
void NetworkGameClient::requestTransfer(const ContainerTransfer& transfer) {
    if (!view_.openContainer || transfer.slotIndex < 0 || transfer.slotIndex > 255 ||
        transfer.amount <= 0 || transfer.amount > 255) return;
    const auto cell = *view_.openContainer;
    const std::string key = FurnitureKey().of(ViewFurniture{"cofre", cell.column, cell.row});
    if (transfer.containerId != key) return;
    sendCommand(protocol::ContainerTransferMessage{
            static_cast<uint16_t>(cell.column), static_cast<uint16_t>(cell.row),
            transfer.direction == TransferDirection::ToContainer ?
                protocol::ContainerDirection::ToContainer : protocol::ContainerDirection::ToInventory,
            static_cast<uint8_t>(transfer.slotIndex), static_cast<uint8_t>(transfer.amount)});
}


ViewInventorySlot NetworkGameClient::inventorySlotFor(const ServerInventorySlot& slot) const {
    ViewInventorySlot view{slot.slot, slot.content_id, slot.count, slot.tradable};
    // La calidad viaja en ServerInventorySlot.quality (1..5 BASE..PERFECT,
    // como ServerCrop): qualityFor la traduce al enum del cliente y el HUD
    // dibuja el sprite de esa calidad.
    view.quality = qualityFor(slot.quality);
    if (slot.footprint_columns > 0 && slot.footprint_rows > 0) {
        view.footprint = world::GridSpan{slot.footprint_columns, slot.footprint_rows};
    }
    if (slot.side_footprint_columns > 0 && slot.side_footprint_rows > 0) {
        view.sideFootprint = world::GridSpan{slot.side_footprint_columns, slot.side_footprint_rows};
    }
    return view;
}

}  // namespace game
