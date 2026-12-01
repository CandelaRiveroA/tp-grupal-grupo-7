#include "product.h"

#include <map>
#include <typeinfo>

Product::Product(ItemID id, uint16_t base_price, Quality quality):
        Item(id, true), base_price(base_price), quality(quality) {}

uint16_t Product::base_price_for(ItemID id) {
    static const std::map<ItemID, uint16_t> prices = {
            {ItemID::STRAWBERRY, 25},  {ItemID::GREEN_ONION, 12},     {ItemID::POTATO, 18},
            {ItemID::PUMPKIN, 50},     {ItemID::STRAWBERRY_SEED, 20}, {ItemID::ONION_SEED, 20},
            {ItemID::POTATO_SEED, 20}, {ItemID::PUMPKIN_SEED, 20},    {ItemID::EGG, 3},
            {ItemID::MILK, 30},        {ItemID::COAL_ORB, 10},        {ItemID::LAPIS_ORB, 100},
            {ItemID::SILVER_ORB, 250}, {ItemID::GOLD_ORB, 750},
    };

    const auto it = prices.find(id);
    return it != prices.end() ? it->second : 0;
}

bool Product::has_quality_variants(ItemID id) {
    return id == ItemID::STRAWBERRY || id == ItemID::GREEN_ONION || id == ItemID::POTATO ||
           id == ItemID::PUMPKIN;
}

uint16_t Product::get_final_price() const {
    float multipliers[] = {1.0f, 1.25f, 2.0f, 4.0f, 8.0f};
    return static_cast<uint16_t>(this->base_price *
                                 multipliers[static_cast<int>(this->quality) - 1]);
}

bool Product::is_stackable_with(const Item& other) const {
    if (!Item::is_stackable_with(other)) {
        return false;
    }

    // Hacemos downcast seguro para ver si 'other' también es un Product
    // Usamos dynamic_cast porque necesitamos saber el tipo real en tiempo de ejecución.
    const Product* other_prod = dynamic_cast<const Product*>(&other);

    // Si 'other' es un producto, deben tener la misma calidad.
    // Si por algún motivo 'other' no fuera un Product (raro, porque tendrían distinto ID), retorna
    // false.
    return other_prod != nullptr && this->quality == other_prod->quality;
}

Quality Product::get_quality() const { return this->quality; }

std::unique_ptr<Item> Product::clone() const {
    return std::make_unique<Product>(this->id, this->base_price, this->quality);
}
