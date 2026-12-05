#include "lapis_rock.h"

#include <cstdlib>
#include <memory>
#include <utility>

#include "../entities/dropped_item.h"
#include "../inventory/product.h"
#include "../map/world.h"

LapisRock::LapisRock(uint16_t x, uint16_t y, const GameConfig& config): Mineral(x, y, 2, config) {}

void LapisRock::mine_mineral(World& w) {
    uint16_t rx = this->pos_x;
    uint16_t ry = this->pos_y;

    int chance = std::rand() % 100;

    // La roca se rompe siempre; desde acá this queda destruido (solo rx y ry).
    w.remove_entity(this);
    if (chance > 15) {
        auto orb = std::make_unique<Product>(ItemID::LAPIS_ORB, this->price_for(ItemID::LAPIS_ORB),
                                             Quality::BASE);
        auto drop = std::make_unique<DroppedItem>(std::move(orb), rx, ry);
        w.set_entity_at(rx, ry, std::move(drop));
    }
}

ItemID LapisRock::get_drop_id() const { return ItemID::LAPIS_ORB; }
