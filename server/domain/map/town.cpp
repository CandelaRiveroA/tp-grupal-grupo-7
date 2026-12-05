#include "town.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>

#include "../inventory/product.h"
#include "../inventory/tool.h"
#include "../npc/marnie.h"
#include "../npc/robin.h"

Town::Town(uint16_t width, uint16_t height, const GameConfig& config):
        Scene(width, height), config_(&config) {}

static CatalogEntry make_seed_entry(ItemID id, const GameConfig& config) {
    const uint16_t price = config.buy_price(id);

    return {id, price,
            [id, price]() { return std::make_unique<Product>(id, price, Quality::BASE); }};
}

static std::unique_ptr<Merchant> make_pierre(uint16_t x, uint16_t y, const GameConfig& config) {
    std::map<std::string, CatalogEntry> sell = {
            {"semilla_frutilla", make_seed_entry(ItemID::STRAWBERRY_SEED, config)},
            {"semilla_cebolla", make_seed_entry(ItemID::ONION_SEED, config)},
            {"semilla_papa", make_seed_entry(ItemID::POTATO_SEED, config)},
            {"semilla_calabaza", make_seed_entry(ItemID::PUMPKIN_SEED, config)},
    };
    std::map<std::string, ItemID> buy = {
            {"frutilla", ItemID::STRAWBERRY}, {"cebolla", ItemID::GREEN_ONION},
            {"papa", ItemID::POTATO},         {"calabaza", ItemID::PUMPKIN},
            {"leche", ItemID::MILK},          {"huevo", ItemID::EGG},
    };
    std::map<ItemID, uint16_t> buy_prices;
    for (const ItemID id: {ItemID::STRAWBERRY, ItemID::GREEN_ONION, ItemID::POTATO, ItemID::PUMPKIN,
                           ItemID::MILK, ItemID::EGG}) {
        buy_prices[id] = config.sell_price(id);
    }
    return std::make_unique<Merchant>(x, y, "Pierre", "pierre", std::move(sell), std::move(buy),
                                      std::move(buy_prices));
}

// Herramientas de Clint: se entregan gratis (precio 0), por si el jugador perdió una.
static CatalogEntry make_tool_entry(ItemID id) {
    return {id, 0, [id]() { return std::make_unique<Tool>(id); }};
}

static std::unique_ptr<Merchant> make_clint(uint16_t x, uint16_t y, const GameConfig& config) {
    std::map<std::string, CatalogEntry> sell = {
            {"pico", make_tool_entry(ItemID::PICKAXE)},
            {"pala", make_tool_entry(ItemID::SHOVEL)},
            {"regadera", make_tool_entry(ItemID::WATERING_CAN)},
            {"espada", make_tool_entry(ItemID::SWORD)},
    };
    std::map<std::string, ItemID> buy = {
            {"carbon", ItemID::COAL_ORB},
            {"lapislazuli", ItemID::LAPIS_ORB},
            {"plata", ItemID::SILVER_ORB},
            {"oro", ItemID::GOLD_ORB},
    };

    std::map<ItemID, uint16_t> buy_prices;
    for (const auto& entry: buy) {
        buy_prices[entry.second] = config.sell_price(entry.second);
    }

    return std::make_unique<Merchant>(x, y, "Clint", "clint", std::move(sell), std::move(buy),
                                      std::move(buy_prices));
}

void Town::place_default_merchants() {
    place_merchant(std::make_unique<Marnie>(4, 3, *this->config_));
    place_merchant(std::make_unique<Robin>(7, 3, *this->config_));
    place_merchant(make_pierre(10, 3, *this->config_));
    place_merchant(make_clint(13, 3, *this->config_));
}

std::unique_ptr<Merchant> Town::make_merchant(worldmodel::MarkerKind kind, uint16_t x, uint16_t y,
                                              const GameConfig& config) {
    if (kind == worldmodel::MarkerKind::MerchantMarnie) {
        return std::make_unique<Marnie>(x, y, config);
    }
    if (kind == worldmodel::MarkerKind::MerchantRobin) {
        return std::make_unique<Robin>(x, y, config);
    }
    if (kind == worldmodel::MarkerKind::MerchantPierre) {
        return make_pierre(x, y, config);
    }
    if (kind == worldmodel::MarkerKind::MerchantClint) {
        return make_clint(x, y, config);
    }
    return nullptr;
}
