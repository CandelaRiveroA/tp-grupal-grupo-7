#include "match_persistence.h"

#include <fstream>
#include <stdexcept>

#include <toml++/toml.hpp>

#include "domain/animals/animal.h"
#include "domain/animals/chicken.h"
#include "domain/animals/cow.h"
#include "domain/crops/crop.h"
#include "domain/crops/green_onion.h"
#include "domain/crops/potato.h"
#include "domain/crops/pumpkin.h"
#include "domain/crops/strawberry.h"
#include "domain/entities/dropped_item.h"
#include "domain/furniture/bed.h"
#include "domain/furniture/chest_entity.h"
#include "domain/furniture/furniture.h"
#include "domain/inventory/decoration_item.h"
#include "domain/inventory/product.h"
#include "domain/inventory/tool.h"
#include "domain/map/barn.h"
#include "domain/map/farm.h"

namespace {

CharacterAppearance read_appearance(const toml::table& player) {
    CharacterAppearance appearance;
    const auto app = player["appearance"];
    appearance.skin = static_cast<uint8_t>(app["skin"].value_or<int64_t>(0));
    appearance.eyes = static_cast<uint8_t>(app["eyes"].value_or<int64_t>(0));
    appearance.hair = static_cast<uint8_t>(app["hair"].value_or<int64_t>(0));
    appearance.hairColor = static_cast<uint8_t>(app["hair_color"].value_or<int64_t>(0));
    appearance.shirt = static_cast<uint8_t>(app["shirt"].value_or<int64_t>(0));
    appearance.pants = static_cast<uint8_t>(app["pants"].value_or<int64_t>(0));
    appearance.pantsColor = static_cast<uint8_t>(app["pants_color"].value_or<int64_t>(0));
    appearance.accessory = static_cast<uint8_t>(app["accessory"].value_or<int64_t>(0));
    return appearance;
}

bool is_tool_id(ItemID id) {
    return id == ItemID::PICKAXE || id == ItemID::SHOVEL || id == ItemID::WATERING_CAN ||
           id == ItemID::SWORD;
}

bool is_decoration_id(ItemID id) {
    return id == ItemID::DECORATION || id == ItemID::CHEST || id == ItemID::BED;
}

std::unique_ptr<Item> make_item(ItemID id, Quality quality, uint16_t model_id,
                                const GameConfig& config) {
    if (id == ItemID::NONE) {
        return nullptr;
    }
    if (is_tool_id(id)) {
        return std::make_unique<Tool>(id);
    }
    if (is_decoration_id(id)) {
        return std::make_unique<DecorationItem>(id, model_id);
    }
    return std::make_unique<Product>(id, Product::base_price_for(id, config), quality);
}

std::unique_ptr<Crop> make_crop(ItemID product_id, uint16_t x, uint16_t y,
                                const GameConfig& config) {
    switch (product_id) {
        case ItemID::STRAWBERRY:
            return std::make_unique<Strawberry>(x, y, config);
        case ItemID::GREEN_ONION:
            return std::make_unique<GreenOnion>(x, y, config);
        case ItemID::POTATO:
            return std::make_unique<Potato>(x, y, config);
        case ItemID::PUMPKIN:
            return std::make_unique<Pumpkin>(x, y, config);
        default:
            return nullptr;
    }
}

toml::table serialize_item_slot(const SavedItemSlot& slot) {
    toml::table tbl;
    tbl.insert("slot", static_cast<int64_t>(slot.slot_index));
    tbl.insert("item_id", static_cast<int64_t>(slot.item_id));
    tbl.insert("amount", static_cast<int64_t>(slot.amount));
    tbl.insert("quality", static_cast<int64_t>(slot.quality));
    if (slot.model_id != 0) {
        tbl.insert("model_id", static_cast<int64_t>(slot.model_id));
    }
    return tbl;
}

SavedItemSlot deserialize_item_slot(const toml::table& tbl) {
    SavedItemSlot slot;
    slot.slot_index = static_cast<uint8_t>(tbl["slot"].value_or<int64_t>(0));
    slot.item_id = static_cast<ItemID>(tbl["item_id"].value_or<int64_t>(0));
    slot.amount = static_cast<uint8_t>(tbl["amount"].value_or<int64_t>(0));
    slot.quality = static_cast<Quality>(tbl["quality"].value_or<int64_t>(1));
    slot.model_id = static_cast<uint16_t>(tbl["model_id"].value_or<int64_t>(0));
    return slot;
}

std::vector<SavedItemSlot> snapshot_inventory(const Inventory& inv) {
    std::vector<SavedItemSlot> result;
    for (uint8_t i = 0; i < inv.get_max_slots(); ++i) {
        const Item* item = inv.peek_item(i);
        if (!item) {
            continue;
        }
        SavedItemSlot slot;
        slot.slot_index = i;
        slot.item_id = item->get_id();
        slot.amount = inv.get_amount(i);
        slot.quality = item->get_quality();
        if (const auto* deco = dynamic_cast<const DecorationItem*>(item)) {
            slot.model_id = deco->get_model_id();
        }
        result.push_back(slot);
    }
    return result;
}

void restore_inventory(const std::vector<SavedItemSlot>& slots, Inventory& inv,
                       const GameConfig& config) {
    inv.clear();
    for (const auto& s: slots) {
        auto item = make_item(s.item_id, s.quality, s.model_id, config);
        if (item && s.amount > 0) {
            inv.set_slot(s.slot_index, std::move(item), s.amount);
        }
    }
}

bool is_dungeon_scene(const SceneId& id) { return id.rfind("dungeon_", 0) == 0; }

}  // namespace

MatchPersistence::MatchPersistence(std::filesystem::path saves_dir):
        saves_dir_(std::move(saves_dir)) {
    ensure_saves_dir();
}

void MatchPersistence::ensure_saves_dir() const {
    std::error_code error;
    std::filesystem::create_directories(saves_dir_, error);
    if (error) {
        throw std::runtime_error("No se pudo crear el directorio de guardado '" +
                                 saves_dir_.string() + "': " + error.message());
    }
}

std::filesystem::path MatchPersistence::save_path_for(const std::string& code_match) const {
    return saves_dir_ / (code_match + ".toml");
}

bool MatchPersistence::exists(const std::string& code_match) const {
    return std::filesystem::exists(save_path_for(code_match));
}

SavedPlayerData MatchPersistence::snapshot_player(const std::string& username,
                                                  const std::string& character_name,
                                                  uint8_t cabin_k, const Player& player) {
    SavedPlayerData data;
    data.username = username;
    data.character_name = character_name;
    data.appearance = player.get_appearance();
    data.cabin_k = cabin_k;
    data.home_scene = player.get_home_scene();
    data.home_x = player.get_home_x();
    data.home_y = player.get_home_y();
    data.gold = player.get_gold();
    data.hp = player.get_health();
    data.max_hp = player.get_max_health();
    data.energy = player.get_energy();
    data.max_energy = player.get_max_energy();
    data.inventory = snapshot_inventory(player.get_inventory());
    return data;
}

void MatchPersistence::restore_player(const SavedPlayerData& data, Player& player,
                                      const GameConfig& config) {
    player.set_appearance(data.appearance);
    if (!data.home_scene.empty()) {
        player.set_home(data.home_scene, data.home_x, data.home_y);
    }
    player.set_home(data.home_scene, data.home_x, data.home_y);
    player.set_gold(data.gold);
    player.set_max_health(data.max_hp);
    player.set_health(data.hp);
    player.set_max_energy(data.max_energy);
    player.set_energy(data.energy);
    restore_inventory(data.inventory, player.get_inventory(), config);
}

void MatchPersistence::save(const std::string& code_match, const std::string& world_name,
                            const World& world,
                            const std::map<std::string, SavedPlayerData>& players) const {
    toml::table root;

    // 1. Metadata
    toml::table meta;
    meta.insert("format_version", 1);
    meta.insert("code_match", code_match);
    meta.insert("world_name", world_name);
    meta.insert("day", static_cast<int64_t>(world.get_day()));
    meta.insert("multiplayer", players.size() > 1);
    root.insert("meta", std::move(meta));

    // 2. Community Center + recompensas globales
    const auto cc_state = world.get_community_center().export_state();
    toml::table cc;
    cc.insert("gold_donated", static_cast<int64_t>(cc_state.gold_donated));
    cc.insert("consecutive_skeleton_rooms",
              static_cast<int64_t>(cc_state.consecutive_skeleton_rooms));
    cc.insert("last_skeleton_room", static_cast<int64_t>(cc_state.last_skeleton_room));
    cc.insert("skull_survived_without_damage", cc_state.skull_survived_without_damage);
    cc.insert("market_discount_active", world.is_market_discount_active());
    cc.insert("double_sell_active", world.is_double_sell_active());
    cc.insert("community_victory", world.is_community_victory());

    toml::array completed_arr;
    for (const auto& [set_id, done]: cc_state.completed) {
        if (done) {
            completed_arr.push_back(static_cast<int64_t>(set_id));
        }
    }
    cc.insert("completed_sets", std::move(completed_arr));

    auto write_item_map = [](const std::unordered_map<ItemID, uint32_t>& m) {
        toml::array arr;
        for (const auto& [id, qty]: m) {
            toml::table entry;
            entry.insert("item_id", static_cast<int64_t>(id));
            entry.insert("qty", static_cast<int64_t>(qty));
            arr.push_back(std::move(entry));
        }
        return arr;
    };
    cc.insert("crop_donations", write_item_map(cc_state.crop_donations));
    cc.insert("mineral_donations", write_item_map(cc_state.mineral_donations));
    cc.insert("animal_donations", write_item_map(cc_state.animal_donations));

    auto write_u16_map = [](const std::unordered_map<uint16_t, uint16_t>& m) {
        toml::array arr;
        for (const auto& [k, v]: m) {
            toml::table entry;
            entry.insert("key", static_cast<int64_t>(k));
            entry.insert("val", static_cast<int64_t>(v));
            arr.push_back(std::move(entry));
        }
        return arr;
    };
    cc.insert("orc_kills_by_group", write_u16_map(cc_state.orc_kills_by_group));
    cc.insert("vampire_kills_by_pair", write_u16_map(cc_state.vampire_kills_by_pair));
    root.insert("community_center", std::move(cc));

    // 3. Jugadores
    toml::array players_arr;
    for (const auto& [username, pdata]: players) {
        toml::table ptbl;
        ptbl.insert("username", username);
        ptbl.insert("character_name", pdata.character_name);
        ptbl.insert("cabin_k", static_cast<int64_t>(pdata.cabin_k));
        ptbl.insert("home_scene", pdata.home_scene);
        ptbl.insert("home_x", static_cast<int64_t>(pdata.home_x));
        ptbl.insert("home_y", static_cast<int64_t>(pdata.home_y));
        ptbl.insert("gold", static_cast<int64_t>(pdata.gold));
        ptbl.insert("hp", static_cast<int64_t>(pdata.hp));
        ptbl.insert("max_hp", static_cast<int64_t>(pdata.max_hp));
        ptbl.insert("energy", static_cast<int64_t>(pdata.energy));
        ptbl.insert("max_energy", static_cast<int64_t>(pdata.max_energy));

        toml::table app;
        app.insert("skin", static_cast<int64_t>(pdata.appearance.skin));
        app.insert("eyes", static_cast<int64_t>(pdata.appearance.eyes));
        app.insert("hair", static_cast<int64_t>(pdata.appearance.hair));
        app.insert("hair_color", static_cast<int64_t>(pdata.appearance.hairColor));
        app.insert("shirt", static_cast<int64_t>(pdata.appearance.shirt));
        app.insert("pants", static_cast<int64_t>(pdata.appearance.pants));
        app.insert("pants_color", static_cast<int64_t>(pdata.appearance.pantsColor));
        app.insert("accessory", static_cast<int64_t>(pdata.appearance.accessory));
        ptbl.insert("appearance", std::move(app));

        toml::array inv_arr;
        for (const auto& slot: pdata.inventory) {
            inv_arr.push_back(serialize_item_slot(slot));
        }
        ptbl.insert("inventory", std::move(inv_arr));
        players_arr.push_back(std::move(ptbl));
    }
    root.insert("players", std::move(players_arr));

    // 4. Granja: suelo arado/regado + cultivos
    const Farm& farm = world.get_farm();
    toml::array soil_arr;
    toml::array crops_arr;
    for (uint16_t y = 0; y < farm.get_height(); ++y) {
        for (uint16_t x = 0; x < farm.get_width(); ++x) {
            const SoilState soil = farm.get_soil_state(x, y);
            if (soil != SoilState::NORMAL) {
                toml::table st;
                st.insert("x", static_cast<int64_t>(x));
                st.insert("y", static_cast<int64_t>(y));
                st.insert("state", soil == SoilState::WATERED ? "watered" : "tilled");
                soil_arr.push_back(std::move(st));
            }
            for (const IEntity* entity: farm.get_entity_at(x, y)) {
                if (const auto* crop = dynamic_cast<const Crop*>(entity)) {
                    const auto cs = crop->export_state();
                    toml::table ct;
                    ct.insert("x", static_cast<int64_t>(x));
                    ct.insert("y", static_cast<int64_t>(y));
                    ct.insert("product_id", static_cast<int64_t>(cs.product_id));
                    ct.insert("days_alive", static_cast<int64_t>(cs.days_alive));
                    ct.insert("is_ready", cs.is_ready_to_harvest);
                    ct.insert("times_watered_today", static_cast<int64_t>(cs.times_watered_today));
                    ct.insert("days_watered_successfully",
                              static_cast<int64_t>(cs.days_watered_successfully));
                    ct.insert("quality", static_cast<int64_t>(cs.current_quality));
                    crops_arr.push_back(std::move(ct));
                }
            }
        }
    }
    root.insert("farm_soil", std::move(soil_arr));
    root.insert("crops", std::move(crops_arr));

    // 5. Animales (en el establo), cofres, muebles y objetos tirados en escenas no-dungeon
    toml::array animals_arr;
    toml::array chests_arr;
    toml::array furniture_arr;
    toml::array dropped_arr;

    for (const SceneId& scene_id: world.get_scene_ids()) {
        if (is_dungeon_scene(scene_id)) {
            continue;
        }
        const Scene& scene = world.get_scene(scene_id);
        for (uint16_t y = 0; y < scene.get_height(); ++y) {
            for (uint16_t x = 0; x < scene.get_width(); ++x) {
                for (const IEntity* entity: scene.get_entity_at(x, y)) {
                    // Para que no se dupliquen muebles
                    if (entity->get_x() != x || entity->get_y() != y) {
                        continue;
                    }
                    if (const auto* animal = dynamic_cast<const Animal*>(entity)) {
                        toml::table at;
                        at.insert("kind", animal->kind_name());
                        at.insert("x", static_cast<int64_t>(x));
                        at.insert("y", static_cast<int64_t>(y));
                        at.insert("days_passed", static_cast<int64_t>(animal->get_days_passed()));
                        if (const auto* cow = dynamic_cast<const Cow*>(animal)) {
                            at.insert("ready_to_milk", cow->get_ready_to_milk());
                        }
                        animals_arr.push_back(std::move(at));
                        continue;
                    }
                    if (dynamic_cast<const Bed*>(entity) != nullptr) {
                        continue;  // Las camas vienen del mapa base del editor.
                    }
                    if (const auto* chest = dynamic_cast<const ChestEntity*>(entity)) {
                        toml::table cht;
                        cht.insert("scene", scene_id);
                        cht.insert("x", static_cast<int64_t>(x));
                        cht.insert("y", static_cast<int64_t>(y));
                        cht.insert("drop_id", static_cast<int64_t>(chest->get_drop_id()));
                        cht.insert("model_id", static_cast<int64_t>(chest->get_model_id()));
                        cht.insert("facing", static_cast<int64_t>(chest->furniture_facing()));
                        toml::array inv_arr;
                        for (const auto& slot: snapshot_inventory(chest->get_inventory())) {
                            inv_arr.push_back(serialize_item_slot(slot));
                        }
                        cht.insert("inventory", std::move(inv_arr));
                        chests_arr.push_back(std::move(cht));
                        continue;
                    }
                    if (const auto* furn = dynamic_cast<const Furniture*>(entity)) {
                        toml::table ft;
                        ft.insert("scene", scene_id);
                        ft.insert("x", static_cast<int64_t>(x));
                        ft.insert("y", static_cast<int64_t>(y));
                        ft.insert("drop_id", static_cast<int64_t>(furn->get_drop_id()));
                        ft.insert("model_id", static_cast<int64_t>(furn->get_model_id()));
                        ft.insert("facing", static_cast<int64_t>(furn->furniture_facing()));
                        furniture_arr.push_back(std::move(ft));
                        continue;
                    }
                    if (const auto* dropped = dynamic_cast<const DroppedItem*>(entity)) {
                        const Item* item = dropped->get_item();
                        if (!item) {
                            continue;
                        }
                        toml::table dt;
                        dt.insert("scene", scene_id);
                        dt.insert("x", static_cast<int64_t>(x));
                        dt.insert("y", static_cast<int64_t>(y));
                        dt.insert("item_id", static_cast<int64_t>(item->get_id()));
                        dt.insert("amount", static_cast<int64_t>(dropped->get_amount()));
                        dt.insert("quality", static_cast<int64_t>(item->get_quality()));
                        if (const auto* deco = dynamic_cast<const DecorationItem*>(item)) {
                            dt.insert("model_id", static_cast<int64_t>(deco->get_model_id()));
                        }
                        dropped_arr.push_back(std::move(dt));
                    }
                }
            }
        }
    }
    root.insert("animals", std::move(animals_arr));
    root.insert("chests", std::move(chests_arr));
    root.insert("furniture", std::move(furniture_arr));
    root.insert("dropped_items", std::move(dropped_arr));

    // Escritura completa (sobreescribe el archivo entero)
    std::ofstream out(save_path_for(code_match), std::ios::trunc);
    if (!out) {
        throw std::runtime_error("No se pudo abrir el archivo de guardado: " + code_match);
    }
    out << root << '\n';
}

SavedMatchData MatchPersistence::load(const std::string& code_match, World& world) const {
    const auto path = save_path_for(code_match);
    toml::table root = toml::parse_file(path.string());
    const GameConfig& config = world.config();

    SavedMatchData result;
    if (const auto* meta = root["meta"].as_table()) {
        result.code_match = (*meta)["code_match"].value_or(std::string(code_match));
        result.world_name = (*meta)["world_name"].value_or<std::string>("");
        world.set_day(static_cast<uint8_t>((*meta)["day"].value_or<int64_t>(1)));
    }

    // 1. Community Center + recompensas
    if (const auto* cc = root["community_center"].as_table()) {
        CommunityCenter::State state;
        state.gold_donated = static_cast<uint32_t>((*cc)["gold_donated"].value_or<int64_t>(0));
        state.consecutive_skeleton_rooms =
                static_cast<uint16_t>((*cc)["consecutive_skeleton_rooms"].value_or<int64_t>(0));
        state.last_skeleton_room =
                static_cast<uint16_t>((*cc)["last_skeleton_room"].value_or<int64_t>(65535));
        state.skull_survived_without_damage =
                (*cc)["skull_survived_without_damage"].value_or<bool>(false);

        if (const auto* arr = (*cc)["completed_sets"].as_array()) {
            for (const auto& node: *arr) {
                if (const auto val = node.value<int64_t>()) {
                    state.completed[static_cast<uint8_t>(*val)] = true;
                }
            }
        }
        auto read_item_map = [](const toml::array* arr, std::unordered_map<ItemID, uint32_t>& dst) {
            if (!arr)
                return;
            for (const auto& node: *arr) {
                if (const auto* t = node.as_table()) {
                    const auto id = static_cast<ItemID>((*t)["item_id"].value_or<int64_t>(0));
                    const auto qty = static_cast<uint32_t>((*t)["qty"].value_or<int64_t>(0));
                    dst[id] = qty;
                }
            }
        };
        read_item_map((*cc)["crop_donations"].as_array(), state.crop_donations);
        read_item_map((*cc)["mineral_donations"].as_array(), state.mineral_donations);
        read_item_map((*cc)["animal_donations"].as_array(), state.animal_donations);

        auto read_u16_map = [](const toml::array* arr,
                               std::unordered_map<uint16_t, uint16_t>& dst) {
            if (!arr)
                return;
            for (const auto& node: *arr) {
                if (const auto* t = node.as_table()) {
                    const auto k = static_cast<uint16_t>((*t)["key"].value_or<int64_t>(0));
                    const auto v = static_cast<uint16_t>((*t)["val"].value_or<int64_t>(0));
                    dst[k] = v;
                }
            }
        };
        read_u16_map((*cc)["orc_kills_by_group"].as_array(), state.orc_kills_by_group);
        read_u16_map((*cc)["vampire_kills_by_pair"].as_array(), state.vampire_kills_by_pair);

        world.get_community_center().import_state(state);
        world.set_market_discount_active((*cc)["market_discount_active"].value_or<bool>(false));
        world.set_double_sell_active((*cc)["double_sell_active"].value_or<bool>(false));
        world.set_community_victory((*cc)["community_victory"].value_or<bool>(false));
    }

    // 2. Jugadores
    if (const auto* arr = root["players"].as_array()) {
        for (const auto& node: *arr) {
            const auto* ptbl = node.as_table();
            if (!ptbl)
                continue;
            SavedPlayerData pdata;
            pdata.username = (*ptbl)["username"].value_or<std::string>("");
            pdata.character_name = (*ptbl)["character_name"].value_or<std::string>("");
            pdata.cabin_k = static_cast<uint8_t>((*ptbl)["cabin_k"].value_or<int64_t>(1));
            pdata.home_scene = (*ptbl)["home_scene"].value_or<std::string>("");
            pdata.home_x = static_cast<uint16_t>((*ptbl)["home_x"].value_or<int64_t>(0));
            pdata.home_y = static_cast<uint16_t>((*ptbl)["home_y"].value_or<int64_t>(0));
            pdata.gold = static_cast<uint16_t>((*ptbl)["gold"].value_or<int64_t>(0));
            pdata.hp = static_cast<uint16_t>((*ptbl)["hp"].value_or<int64_t>(0));
            pdata.max_hp = static_cast<uint16_t>((*ptbl)["max_hp"].value_or<int64_t>(0));
            pdata.energy = static_cast<uint16_t>((*ptbl)["energy"].value_or<int64_t>(0));
            pdata.max_energy = static_cast<uint16_t>((*ptbl)["max_energy"].value_or<int64_t>(0));

            pdata.appearance = read_appearance(*ptbl);
            if (const auto* inv_arr = (*ptbl)["inventory"].as_array()) {
                for (const auto& snode: *inv_arr) {
                    if (const auto* st = snode.as_table()) {
                        pdata.inventory.push_back(deserialize_item_slot(*st));
                    }
                }
            }
            if (!pdata.username.empty()) {
                result.players[pdata.username] = std::move(pdata);
            }
        }
    }

    // 3. Suelo de la granja
    Farm& farm = world.get_farm();
    if (const auto* arr = root["farm_soil"].as_array()) {
        for (const auto& node: *arr) {
            const auto* st = node.as_table();
            if (!st)
                continue;
            const auto x = static_cast<uint16_t>((*st)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*st)["y"].value_or<int64_t>(0));
            const std::string state = (*st)["state"].value_or<std::string>("tilled");
            farm.till_soil(x, y);
            if (state == "watered") {
                farm.water_soil(x, y);
            }
        }
    }

    // 4. Cultivos
    if (const auto* arr = root["crops"].as_array()) {
        for (const auto& node: *arr) {
            const auto* ct = node.as_table();
            if (!ct)
                continue;
            const auto x = static_cast<uint16_t>((*ct)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*ct)["y"].value_or<int64_t>(0));
            const auto prod_id = static_cast<ItemID>((*ct)["product_id"].value_or<int64_t>(0));
            auto crop = make_crop(prod_id, x, y, config);
            if (!crop)
                continue;
            Crop::CropState cs;
            cs.days_alive = static_cast<uint16_t>((*ct)["days_alive"].value_or<int64_t>(0));
            cs.is_ready_to_harvest = (*ct)["is_ready"].value_or<bool>(false);
            cs.times_watered_today =
                    static_cast<uint16_t>((*ct)["times_watered_today"].value_or<int64_t>(0));
            cs.days_watered_successfully =
                    static_cast<uint16_t>((*ct)["days_watered_successfully"].value_or<int64_t>(0));
            cs.product_id = prod_id;
            cs.current_quality = static_cast<Quality>((*ct)["quality"].value_or<int64_t>(1));
            crop->restore_state(cs);
            farm.add_crop(std::move(crop));
        }
    }

    // 5. Animales
    if (const auto* arr = root["animals"].as_array()) {
        for (const auto& node: *arr) {
            const auto* at = node.as_table();
            if (!at)
                continue;
            const std::string kind = (*at)["kind"].value_or<std::string>("");
            const auto x = static_cast<uint16_t>((*at)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*at)["y"].value_or<int64_t>(0));
            const auto days = static_cast<uint8_t>((*at)["days_passed"].value_or<int64_t>(0));
            if (kind == "cow") {
                auto cow = std::make_unique<Cow>(x, y);
                cow->set_days_passed(days);
                cow->set_ready_to_milk((*at)["ready_to_milk"].value_or<bool>(false));
                world.add_animal(std::move(cow));
            } else if (kind == "chicken") {
                auto chicken = std::make_unique<Chicken>(x, y);
                chicken->set_days_passed(days);
                world.add_animal(std::move(chicken));
            }
        }
    }

    // 6. Cofres
    if (const auto* arr = root["chests"].as_array()) {
        for (const auto& node: *arr) {
            const auto* cht = node.as_table();
            if (!cht)
                continue;
            const SceneId scene_id = (*cht)["scene"].value_or<std::string>("");
            const auto x = static_cast<uint16_t>((*cht)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*cht)["y"].value_or<int64_t>(0));
            const auto drop_id = static_cast<ItemID>((*cht)["drop_id"].value_or<int64_t>(0));
            const auto model_id = static_cast<uint16_t>((*cht)["model_id"].value_or<int64_t>(0));
            const auto facing = static_cast<uint8_t>((*cht)["facing"].value_or<int64_t>(0));
            auto chest = std::make_unique<ChestEntity>(x, y, drop_id, model_id, facing);
            std::vector<SavedItemSlot> slots;
            if (const auto* inv_arr = (*cht)["inventory"].as_array()) {
                for (const auto& snode: *inv_arr) {
                    if (const auto* st = snode.as_table()) {
                        slots.push_back(deserialize_item_slot(*st));
                    }
                }
            }
            restore_inventory(slots, chest->get_inventory(), config);
            world.get_scene(scene_id).set_entity_at(x, y, std::move(chest));
        }
    }

    // 7. Muebles decorativos
    if (const auto* arr = root["furniture"].as_array()) {
        for (const auto& node: *arr) {
            const auto* ft = node.as_table();
            if (!ft)
                continue;
            const SceneId scene_id = (*ft)["scene"].value_or<std::string>("");
            const auto x = static_cast<uint16_t>((*ft)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*ft)["y"].value_or<int64_t>(0));
            const auto drop_id = static_cast<ItemID>((*ft)["drop_id"].value_or<int64_t>(0));
            const auto model_id = static_cast<uint16_t>((*ft)["model_id"].value_or<int64_t>(0));
            const auto facing = static_cast<uint8_t>((*ft)["facing"].value_or<int64_t>(0));
            world.get_scene(scene_id).set_entity_at(
                    x, y, std::make_unique<Furniture>(x, y, drop_id, model_id, facing));
        }
    }

    // 8. Objetos tirados en el piso (ej. huevos)
    if (const auto* arr = root["dropped_items"].as_array()) {
        for (const auto& node: *arr) {
            const auto* dt = node.as_table();
            if (!dt)
                continue;
            const SceneId scene_id = (*dt)["scene"].value_or<std::string>("");
            const auto x = static_cast<uint16_t>((*dt)["x"].value_or<int64_t>(0));
            const auto y = static_cast<uint16_t>((*dt)["y"].value_or<int64_t>(0));
            const auto item_id = static_cast<ItemID>((*dt)["item_id"].value_or<int64_t>(0));
            const auto amount = static_cast<uint8_t>((*dt)["amount"].value_or<int64_t>(1));
            const auto quality = static_cast<Quality>((*dt)["quality"].value_or<int64_t>(1));
            const auto model_id = static_cast<uint16_t>((*dt)["model_id"].value_or<int64_t>(0));
            auto item = make_item(item_id, quality, model_id, config);
            if (!item)
                continue;
            world.get_scene(scene_id).set_entity_at(
                    x, y, std::make_unique<DroppedItem>(std::move(item), x, y, amount));
        }
    }

    return result;
}

std::vector<SavedMatchSummary> MatchPersistence::list_saves() const {
    std::vector<SavedMatchSummary> result;
    if (!std::filesystem::exists(saves_dir_)) {
        return result;
    }
    for (const auto& entry: std::filesystem::directory_iterator(saves_dir_)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".toml") {
            continue;
        }
        try {
            toml::table root = toml::parse_file(entry.path().string());
            const auto* meta = root["meta"].as_table();
            if (!meta)
                continue;
            SavedMatchSummary summary;
            summary.code_match =
                    (*meta)["code_match"].value_or<std::string>(entry.path().stem().string());
            summary.world_name = (*meta)["world_name"].value_or<std::string>("");
            summary.day = static_cast<uint8_t>((*meta)["day"].value_or<int64_t>(1));
            summary.multiplayer = (*meta)["multiplayer"].value_or<bool>(false);
            if (const auto* arr = root["players"].as_array()) {
                for (const auto& node: *arr) {
                    if (const auto* pt = node.as_table()) {
                        summary.usernames.push_back((*pt)["username"].value_or<std::string>(""));
                        summary.character_names.push_back(
                                (*pt)["character_name"].value_or<std::string>(""));
                    }
                }
            }
            result.push_back(std::move(summary));
        } catch (const std::exception&) {
            // Archivos corruptos o ajenos se ignoran al listar.
        }
    }
    return result;
}

std::vector<SaveSummary> MatchPersistence::list_for(const std::string& username) const {
    std::vector<SaveSummary> result;
    if (username.empty()) {
        return result;
    }
    for (const auto& summary: list_saves()) {
        try {
            const auto root = toml::parse_file(save_path_for(summary.code_match).string());
            const auto* players = root["players"].as_array();
            if (!players)
                continue;
            SaveSummary save;
            save.codeMatch = summary.code_match;
            save.gameName = summary.code_match;
            save.worldName = summary.world_name;
            save.inGameDate = "Día " + std::to_string(summary.day);
            bool belongs = false;
            for (const auto& node: *players) {
                const auto* player = node.as_table();
                if (!player)
                    continue;
                const auto name = (*player)["character_name"].value_or<std::string>("");
                const auto appearance = read_appearance(*player);
                SavePlayer saved{name, appearance};
                if ((*player)["username"].value_or<std::string>("") == username) {
                    belongs = true;
                    save.gold = static_cast<uint32_t>((*player)["gold"].value_or<int64_t>(0));
                    save.players.insert(save.players.begin(), saved);
                } else {
                    save.players.push_back(saved);
                }
            }
            if (belongs)
                result.push_back(std::move(save));
        } catch (const std::exception&) {
            // Un guardado ilegible no impide listar los demás.
        }
    }
    return result;
}
