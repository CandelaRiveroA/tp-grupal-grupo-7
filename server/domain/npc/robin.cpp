#include "robin.h"

#include <algorithm>
#include <memory>
#include <random>

#include "../furniture/furniture_catalog.h"
#include "../inventory/decoration_item.h"

Robin::Robin(uint16_t x, uint16_t y, const GameConfig& config):
        Merchant(x, y, "Robin", "robin"), full_pool(), current_offset(0) {
    for (const auto& def: FurnitureCatalog::all()) {
        const uint16_t price = config.furniture_price(def.content_id, def.price);
        full_pool.push_back({def.content_id, {def.item, price, [def]() {
                                                  return std::make_unique<DecorationItem>(
                                                          def.item, def.model);
                                              }}});
    }

    // mezclar una vez antes de empezar la rotación.
    std::mt19937 generator(std::random_device{}());
    std::shuffle(full_pool.begin(), full_pool.end(), generator);

    on_new_day();
}

// Hasta siete modelos por día; todos aparecen al recorrer el catálogo.
void Robin::on_new_day() {
    sell_catalog.clear();
    if (full_pool.empty()) {
        return;
    }

    // Los cofres están disponibles todos los días.
    for (const auto& [item_name, entry]: full_pool) {
        if (entry.id == ItemID::CHEST) {
            sell_catalog[item_name] = entry;
        }
    }

    std::size_t visited = 0;
    while (sell_catalog.size() < 8 && visited < full_pool.size()) {
        const auto& [item_name, entry] = full_pool[current_offset];

        if (entry.id != ItemID::CHEST) {
            sell_catalog[item_name] = entry;
        }

        current_offset = (current_offset + 1) % full_pool.size();
        ++visited;
    }
}
