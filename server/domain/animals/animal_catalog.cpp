#include "animal_catalog.h"

#include "chicken.h"
#include "cow.h"

AnimalCatalog::AnimalCatalog(const GameConfig& config):
        entries{
                {ItemID::COW,
                 {"vacas", "cow", config.cow.limit, config.cow.buy_price, config.cow.sell_price,
                  [](uint16_t x, uint16_t y) { return std::make_unique<Cow>(x, y); }}},
                {ItemID::CHICKEN,
                 {"gallinas", "chicken", config.chicken.limit, config.chicken.buy_price,
                  config.chicken.sell_price,
                  [](uint16_t x, uint16_t y) { return std::make_unique<Chicken>(x, y); }}},
        } {}

const std::map<ItemID, AnimalOffer>& AnimalCatalog::offers() const { return entries; }

const AnimalOffer* AnimalCatalog::find(ItemID type) const {
    const auto found = entries.find(type);
    return found != entries.end() ? &found->second : nullptr;
}
