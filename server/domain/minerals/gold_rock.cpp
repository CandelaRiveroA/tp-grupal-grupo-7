#include "gold_rock.h"

#include <memory>
#include <utility>

#include "../entities/dropped_item.h"
#include "../inventory/product.h"
#include "../map/world.h"

GoldRock::GoldRock(uint16_t x, uint16_t y, const GameConfig& config): Mineral(x, y, 4, config) {}

void GoldRock::mine_mineral(World& w) {
    uint16_t rx = this->pos_x;
    uint16_t ry = this->pos_y;

    // Desde acá this queda destruido: solo se usan rx y ry.
    w.remove_entity(this);
    auto orb = std::make_unique<Product>(ItemID::GOLD_ORB, this->price_for(ItemID::GOLD_ORB),
                                         Quality::BASE);
    auto drop = std::make_unique<DroppedItem>(std::move(orb), rx, ry);

    w.set_entity_at(rx, ry, std::move(drop));
}

ItemID GoldRock::get_drop_id() const { return ItemID::GOLD_ORB; }
