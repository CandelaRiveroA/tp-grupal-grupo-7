#include "game_config.h"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <utility>

#include <toml++/toml.hpp>

namespace {

struct ProductDefault {
    const char* name;
    ItemID id;
    uint16_t price;
};

constexpr auto kProductDefaults = std::to_array<ProductDefault>({
        {"strawberry", ItemID::STRAWBERRY, 25},
        {"green_onion", ItemID::GREEN_ONION, 12},
        {"potato", ItemID::POTATO, 18},
        {"pumpkin", ItemID::PUMPKIN, 50},
        {"strawberry_seed", ItemID::STRAWBERRY_SEED, 20},
        {"onion_seed", ItemID::ONION_SEED, 20},
        {"potato_seed", ItemID::POTATO_SEED, 20},
        {"pumpkin_seed", ItemID::PUMPKIN_SEED, 20},
        {"egg", ItemID::EGG, 3},
        {"milk", ItemID::MILK, 30},
        {"coal_orb", ItemID::COAL_ORB, 10},
        {"lapis_orb", ItemID::LAPIS_ORB, 100},
        {"silver_orb", ItemID::SILVER_ORB, 250},
        {"gold_orb", ItemID::GOLD_ORB, 750},
});

struct FurnitureDefault {
    const char* name;
    uint16_t price;
};

constexpr auto kFurnitureDefaults = std::to_array<FurnitureDefault>({
        {"mesa_1", 200},       {"mesa_2", 200},       {"mesa_3", 200},       {"mesa_4", 200},
        {"mesa_5", 200},       {"mesa_6", 200},       {"mesa_7", 200},       {"mesa_8", 200},
        {"silla_1", 90},       {"silla_2", 90},       {"silla_3", 90},       {"silla_4", 90},
        {"cofre", 300},        {"comoda_1", 250},     {"comoda_2", 250},     {"comoda_3", 250},
        {"comoda_4", 250},     {"sillon_1", 400},     {"sillon_2", 400},     {"sillon_3", 400},
        {"biblioteca_1", 350}, {"biblioteca_2", 350}, {"biblioteca_3", 350}, {"biblioteca_4", 350},
        {"planta_1", 60},      {"planta_2", 60},      {"planta_3", 60},      {"planta_4", 60},
        {"planta_5", 60},      {"planta_6", 60},
});

uint16_t read_u16(int64_t value, uint16_t fallback) {
    if (value < 0 || value > 65535) {
        return fallback;
    }
    return static_cast<uint16_t>(value);
}

uint8_t read_u8(int64_t value, uint8_t fallback) {
    if (value < 0 || value > 255) {
        return fallback;
    }
    return static_cast<uint8_t>(value);
}

uint32_t read_u32(int64_t value, uint32_t fallback) {
    if (value < 0 || value > 4294967295LL) {
        return fallback;
    }
    return static_cast<uint32_t>(value);
}

uint32_t read_positive_u32(int64_t value, uint32_t fallback) {
    return value > 0 ? read_u32(value, fallback) : fallback;
}

}  // namespace

GameConfig::GameConfig() {
    for (const ProductDefault& product: kProductDefaults) {
        prices[product.id] = PriceConfig{product.price, product.price};
    }
    for (const FurnitureDefault& item: kFurnitureDefaults) {
        furniture[item.name] = item.price;
    }
}

const GameConfig& GameConfig::defaults() {
    static const GameConfig config;
    return config;
}

const GameConfig& server_config() {
    static const GameConfig config = [] {
        const char* env_path = std::getenv("TALLER_SERVER_CONFIG");
        const std::string path =
                env_path != nullptr && *env_path != '\0' ? env_path : "config.toml";
        return GameConfig::load(path);
    }();
    return config;
}

GameConfig GameConfig::load(const std::string& path) {
    GameConfig config;

    try {
        if (path.empty() || !std::filesystem::exists(path)) {
            return config;
        }
        const toml::table doc = toml::parse_file(path);

        config.day.duration_seconds =
                read_positive_u32(doc["day"]["duration_seconds"].value_or<int64_t>(
                                          static_cast<int64_t>(config.day.duration_seconds)),
                                  config.day.duration_seconds);

        config.max_players = read_u16(doc["match"]["max_players"].value_or<int64_t>(
                                              static_cast<int64_t>(config.max_players)),
                                      config.max_players);

        config.player.health = read_u16(doc["player"]["health"].value_or<int64_t>(
                                                static_cast<int64_t>(config.player.health)),
                                        config.player.health);
        config.player.energy = read_u16(doc["player"]["energy"].value_or<int64_t>(
                                                static_cast<int64_t>(config.player.energy)),
                                        config.player.energy);
        config.player.sword_damage =
                read_u8(doc["player"]["sword_damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.player.sword_damage)),
                        config.player.sword_damage);
        config.player.wounded_sword_damage =
                read_u8(doc["player"]["wounded_sword_damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.player.wounded_sword_damage)),
                        config.player.wounded_sword_damage);

        config.enemies.skeleton.health =
                read_u8(doc["enemies"]["skeleton"]["health"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.skeleton.health)),
                        config.enemies.skeleton.health);
        config.enemies.skeleton.damage =
                read_u8(doc["enemies"]["skeleton"]["damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.skeleton.damage)),
                        config.enemies.skeleton.damage);

        config.enemies.orc.health =
                read_u8(doc["enemies"]["orc"]["health"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.orc.health)),
                        config.enemies.orc.health);
        config.enemies.orc.damage =
                read_u8(doc["enemies"]["orc"]["damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.orc.damage)),
                        config.enemies.orc.damage);

        config.enemies.vampire.health =
                read_u8(doc["enemies"]["vampire"]["health"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.vampire.health)),
                        config.enemies.vampire.health);
        config.enemies.vampire.damage =
                read_u8(doc["enemies"]["vampire"]["damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.vampire.damage)),
                        config.enemies.vampire.damage);

        config.enemies.vampiress.health =
                read_u8(doc["enemies"]["vampiress"]["health"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.vampiress.health)),
                        config.enemies.vampiress.health);
        config.enemies.vampiress.damage =
                read_u8(doc["enemies"]["vampiress"]["damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.vampiress.damage)),
                        config.enemies.vampiress.damage);

        config.enemies.skull.health =
                read_u8(doc["enemies"]["skull"]["health"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.skull.health)),
                        config.enemies.skull.health);
        config.enemies.skull.damage =
                read_u8(doc["enemies"]["skull"]["damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.skull.damage)),
                        config.enemies.skull.damage);
        config.enemies.skull.green_flame_damage =
                read_u8(doc["enemies"]["skull"]["green_flame_damage"].value_or<int64_t>(
                                static_cast<int64_t>(config.enemies.skull.green_flame_damage)),
                        config.enemies.skull.green_flame_damage);

        config.cow.buy_price = read_u16(doc["animals"]["cow"]["buy_price"].value_or<int64_t>(
                                                static_cast<int64_t>(config.cow.buy_price)),
                                        config.cow.buy_price);
        config.cow.sell_price = read_u16(doc["animals"]["cow"]["sell_price"].value_or<int64_t>(
                                                 static_cast<int64_t>(config.cow.sell_price)),
                                         config.cow.sell_price);
        config.cow.limit = read_u16(doc["animals"]["cow"]["limit"].value_or<int64_t>(
                                            static_cast<int64_t>(config.cow.limit)),
                                    config.cow.limit);

        config.chicken.buy_price =
                read_u16(doc["animals"]["chicken"]["buy_price"].value_or<int64_t>(
                                 static_cast<int64_t>(config.chicken.buy_price)),
                         config.chicken.buy_price);
        config.chicken.sell_price =
                read_u16(doc["animals"]["chicken"]["sell_price"].value_or<int64_t>(
                                 static_cast<int64_t>(config.chicken.sell_price)),
                         config.chicken.sell_price);
        config.chicken.limit = read_u16(doc["animals"]["chicken"]["limit"].value_or<int64_t>(
                                                static_cast<int64_t>(config.chicken.limit)),
                                        config.chicken.limit);

        for (const ProductDefault& product: kProductDefaults) {
            PriceConfig& price = config.prices[product.id];
            price.buy = read_u16(doc["prices"][product.name]["buy"].value_or<int64_t>(
                                         static_cast<int64_t>(price.buy)),
                                 price.buy);
            price.sell = read_u16(doc["prices"][product.name]["sell"].value_or<int64_t>(
                                          static_cast<int64_t>(price.sell)),
                                  price.sell);
        }

        for (const FurnitureDefault& item: kFurnitureDefaults) {
            config.furniture[item.name] = read_u16(
                    doc["furniture"][item.name].value_or<int64_t>(static_cast<int64_t>(item.price)),
                    item.price);
        }
    } catch (const std::exception&) {
        return GameConfig{};
    }

    return config;
}

uint16_t GameConfig::buy_price(ItemID id) const {
    const auto found = prices.find(id);
    return found != prices.end() ? found->second.buy : 0;
}

uint16_t GameConfig::sell_price(ItemID id) const {
    const auto found = prices.find(id);
    return found != prices.end() ? found->second.sell : 0;
}

uint16_t GameConfig::furniture_price(const std::string& content_id, uint16_t fallback) const {
    const auto found = furniture.find(content_id);
    return found != furniture.end() ? found->second : fallback;
}
