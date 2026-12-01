#include "world_view.h"

#include <map>
#include <optional>

#include "domain/furniture/furniture_catalog.h"
#include "domain/inventory/inventory.h"
#include "domain/inventory/item.h"

// Vocabulario compartido con el cliente (inventory.toml y resources.toml).
std::string content_id_for(ItemID id) {
    static const std::map<ItemID, std::string> content_ids = {
            {ItemID::PICKAXE, "pickaxe"},
            {ItemID::SHOVEL, "shovel"},
            {ItemID::WATERING_CAN, "watering_can"},
            {ItemID::SWORD, "sword"},
            {ItemID::SILVER_ORB, "silver"},
            {ItemID::COAL_ORB, "coal"},
            {ItemID::LAPIS_ORB, "lapis"},
            {ItemID::GOLD_ORB, "gold"},
            {ItemID::ROCK, "rock"},
            {ItemID::ROCK_2, "rock_2"},
            {ItemID::ROCK_3, "rock_3"},
            {ItemID::ROCK_4, "rock_4"},
            {ItemID::ROCK_5, "rock_5"},
            {ItemID::ROCK_6, "rock_6"},
            {ItemID::EGG, "egg"},
            {ItemID::MILK, "milk"},
            {ItemID::BED, "bed"},
            {ItemID::CHEST, "cofre"},
            {ItemID::STRAWBERRY, "strawberry"},
            {ItemID::GREEN_ONION, "onion"},
            {ItemID::POTATO, "potato"},
            {ItemID::PUMPKIN, "pumpkin"},
            {ItemID::STRAWBERRY_SEED, "strawberry_seeds"},
            {ItemID::ONION_SEED, "onion_seeds"},
            {ItemID::POTATO_SEED, "potato_seeds"},
            {ItemID::PUMPKIN_SEED, "pumpkin_seeds"}};

    const auto it = content_ids.find(id);
    return it != content_ids.end() ? it->second : "";
}

std::string content_id_for(ItemID id, uint16_t model) {
    const auto* def = FurnitureCatalog::find(id, model);
    return def ? def->content_id : content_id_for(id);
}

std::string content_id_for(const Item& item) {
    return content_id_for(item.get_id(), item.get_model_id());
}

static ResourceDamage damage_for(uint8_t hits_taken, uint8_t hits_to_destroy) {
    if (hits_taken == 0) {
        return ResourceDamage::Intact;
    }

    if (static_cast<unsigned>(hits_taken) + 1 >= hits_to_destroy) {
        return ResourceDamage::Broken;
    }

    return ResourceDamage::Cracked;
}

std::vector<ServerMessage> WorldView::sync(const World& world, uint8_t player_id) const {
    std::vector<ServerMessage> out;
    // El reset va primero: sin él el cliente arrastraría celdas, slots y
    // posiciones que el lote ya no vuelve a describir.
    out.push_back(ServerReset{});

    out.push_back(ServerMapChange{world.get_player(player_id).get_scene()});

    ServerContainerState container;
    if (const IEntity* entity = world.get_open_container(player_id)) {
        container.open = true;
        container.x = entity->get_x();
        container.y = entity->get_y();
        const Inventory& storage = *entity->container_inventory();
        for (uint8_t slot = 0; slot < storage.get_max_slots(); ++slot) {
            if (storage.peek_item(slot) != nullptr) {
                container.inventory_slots.push_back(inventory_slot(storage, slot));
            }
        }
    }
    out.push_back(std::move(container));

    const SceneId scene_id = world.get_player(player_id).get_scene();
    const Scene& scene = world.get_scene(scene_id);

    // Solo los jugadores que están en la misma escena que player_id.
    for (const uint8_t id: world.get_player_ids_in_scene(scene_id)) {
        const Player& player = world.get_player(id);
        const Item* held = player.peek_equipped_item();
        out.push_back(
                ServerPlayerHeld{id, held && held->can_be_traded() ? content_id_for(*held) : ""});
        out.push_back(
                ServerStatus(id, player.get_x(), player.get_y(), player.get_facing(),
                             player.get_appearance(), player.get_health(), player.get_max_health(),
                             player.get_energy(), player.get_max_energy(),
                             (player.faintedByEnergy() || player.faintedByTimeout()) ? 1u : 0u));
    }

    for (const MerchantPlacement& placement: scene.get_merchant_placements()) {
        out.push_back(ServerNpcPlacement{placement.id, placement.x, placement.y});
    }

    for (uint16_t y = 0; y < scene.get_height(); ++y) {
        for (uint16_t x = 0; x < scene.get_width(); ++x) {
            const SoilState soil = scene.get_soil_state(x, y);
            if (soil != SoilState::NORMAL) {
                out.push_back(ServerGroundEffect{x, y, GroundEffect::Dug});
            }
            if (soil == SoilState::WATERED) {
                out.push_back(ServerGroundEffect{x, y, GroundEffect::Watered});
            }
            for (const auto& held: scene.get_cell(x, y).entities) {
                const IEntity* entity = held.get();
                if (const auto animal = entity->animal_snapshot()) {
                    out.push_back(ServerAnimal{animal->id, animal->kind, x, y, animal->facing,
                                               animal->ready_to_milk});
                    continue;
                }
                if (const auto enemy = entity->enemy_snapshot()) {
                    out.push_back(ServerEnemy{enemy->id, enemy->kind, x, y, enemy->facing,
                                              enemy->health, enemy->action});
                    continue;
                }
                if (const auto crop = entity->crop_snapshot()) {
                    out.push_back(ServerCrop{x, y, content_id_for(crop->product), crop->stage,
                                             crop->needs_water, crop->ready,
                                             static_cast<uint8_t>(crop->quality)});
                    continue;
                }
                const auto snap = entity->snapshot();
                if (!snap) {
                    continue;
                }
                if (snap->kind == CellSnapshot::Kind::Resource) {
                    out.push_back(
                            ServerResource{x, y, content_id_for(snap->item),
                                           damage_for(snap->hits_taken, snap->hits_to_destroy)});
                } else if (snap->kind == CellSnapshot::Kind::Furniture) {
                    // El mueble va como ServerFurniture: el cliente no debe
                    // tratarlo como un ítem del piso recogible.
                    const auto* def = FurnitureCatalog::find(snap->item, entity->get_model_id());
                    const std::string content = def ? def->content_id : content_id_for(snap->item);
                    const bool container = entity->container_inventory() != nullptr;
                    const bool interactive =
                            container ? world.container_available(player_id, x, y) : def != nullptr;
                    out.push_back(ServerFurniture{
                            x, y, content, entity->furniture_facing(), interactive,
                            world.container_in_use(scene_id, x, y), def ? def->columns : uint8_t{1},
                            def ? def->rows : uint8_t{1}, def ? def->side_columns : uint8_t{0},
                            def ? def->side_rows : uint8_t{0}});
                } else {
                    const bool interactive = entity->pickup_on_take();
                    const auto* def = FurnitureCatalog::find(snap->item, entity->get_model_id());
                    out.push_back(ServerDropped{
                            x, y, def ? def->content_id : content_id_for(snap->item), interactive});
                }
            }
        }
    }

    // Charcos de sangre: estado persistente del dia (se secan al terminar
    // el dia o los consume una vampira). Van en el MISMO transporte que la
    // tierra tratada, asi el cliente los pinta bajo las entidades.
    for (const auto& [blood_x, blood_y]: scene.blood_puddle_list()) {
        out.push_back(ServerGroundEffect{blood_x, blood_y, GroundEffect::Blood});
    }

    // Las llamas van después de las celdas (el fuego se dibuja encima), en
    // el mismo orden que EnemyBot::appendEntities.
    for (const ProjectileSnapshot& projectile: scene.projectile_snapshots()) {
        out.push_back(ServerProjectile{projectile.id, projectile.kind, projectile.x, projectile.y,
                                       projectile.direction});
    }

    // Los slots vacíos no se mandan: el reset ya los borró del cliente.
    const Inventory& inventory = world.get_player(player_id).get_inventory();
    for (uint8_t slot = 0; slot < inventory.get_max_slots(); ++slot) {
        const Item* item = inventory.peek_item(slot);
        if (item != nullptr) {
            // tradable lo decide el dominio: es la única fuente de la
            // regla "herramienta no se regala" (el cliente solo la lee).
            // get_quality() es virtual: Product devuelve la calidad real;
            // Item base devuelve Quality::BASE = 1 (herramientas, minerales).
            out.push_back(inventory_slot(inventory, slot));
        }
    }
    out.push_back(ServerGold{world.get_player(player_id).get_gold()});
    // Cierra el lote: el cliente aplica todo recién al ver este mensaje.
    for (uint8_t id = 1; id <= 5; ++id) {
        const auto set = static_cast<CommunitySet>(id);
        const auto& center = world.get_community_center();
        ServerCommunityProgress progress{id, center.is_set_completed(set), {}};
        for (const auto& goal: center.goals_for(set)) {
            const uint16_t current = progress.completed ? goal.total : goal.current;
            progress.goals.push_back({goal.id, current, goal.total, current >= goal.total});
        }
        out.push_back(std::move(progress));
    }
    out.push_back(ServerSyncEnd{});
    return out;
}

ServerInventorySlot WorldView::inventory_slot(const Inventory& inventory, uint8_t slot) const {
    const Item* item = inventory.peek_item(slot);
    if (item == nullptr)
        return {slot, 0, "", false};
    const auto* def = FurnitureCatalog::find(item->get_id(), item->get_model_id());
    // get_quality() es virtual: Product devuelve la calidad real;
    // Item base devuelve Quality::BASE = 1 (herramientas, minerales).
    return {slot,
            inventory.get_amount(slot),
            content_id_for(*item),
            item->can_be_traded(),
            static_cast<uint8_t>(item->get_quality()),
            def ? def->columns : uint8_t{0},
            def ? def->rows : uint8_t{0},
            def ? def->side_columns : uint8_t{0},
            def ? def->side_rows : uint8_t{0}};
}
