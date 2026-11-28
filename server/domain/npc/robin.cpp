#include "robin.h"

#include <algorithm>
#include <memory>

#include "../inventory/decoration_item.h"
#include "../furniture/furniture_catalog.h"

Robin::Robin(uint16_t x, uint16_t y):
        Merchant(x, y, "Robin", "robin"), full_pool(), current_offset(0) {
    for (const auto& def: FurnitureCatalog::all()) {
        full_pool.push_back({def.content_id, {def.item, def.price, [def]() {
            return std::make_unique<DecorationItem>(def.item, def.model);
        }}});
    }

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
