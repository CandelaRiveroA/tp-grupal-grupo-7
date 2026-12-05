#include "community_set_rewards.h"

#include <memory>

#include "../inventory/product.h"
#include "../map/world.h"

CommunitySetRewards::CommunitySetRewards():
        rewards{{CommunitySet::CROPS,
                 [](World& world, const GameConfig& config) {
                     const uint16_t strawberry_seed_price =
                             config.sell_price(ItemID::STRAWBERRY_SEED);
                     const uint16_t onion_seed_price = config.sell_price(ItemID::ONION_SEED);
                     const uint16_t potato_seed_price = config.sell_price(ItemID::POTATO_SEED);
                     const uint16_t pumpkin_seed_price = config.sell_price(ItemID::PUMPKIN_SEED);
                     for (uint8_t id: world.get_player_ids()) {
                         Player& player = world.get_player(id);
                         for (int i = 0; i < 5; ++i) {
                             world.give_item_or_gold(
                                     player, std::make_unique<Product>(ItemID::STRAWBERRY_SEED,
                                                                       strawberry_seed_price,
                                                                       Quality::BASE));
                             world.give_item_or_gold(
                                     player,
                                     std::make_unique<Product>(ItemID::ONION_SEED, onion_seed_price,
                                                               Quality::BASE));
                             world.give_item_or_gold(
                                     player,
                                     std::make_unique<Product>(ItemID::POTATO_SEED,
                                                               potato_seed_price, Quality::BASE));
                             world.give_item_or_gold(
                                     player,
                                     std::make_unique<Product>(ItemID::PUMPKIN_SEED,
                                                               pumpkin_seed_price, Quality::BASE));
                         }
                     }
                 }},
                {CommunitySet::MINERALS,
                 [](World& world, const GameConfig&) {
                     for (uint8_t id: world.get_player_ids()) {
                         world.get_player(id).add_gold(500);
                     }
                 }},
                {CommunitySet::ANIMALS,
                 [](World& world, const GameConfig&) {
                     for (uint8_t id: world.get_player_ids()) {
                         Player& player = world.get_player(id);
                         world.reward_animals(player, ItemID::COW, 1);
                         world.reward_animals(player, ItemID::CHICKEN, 2);
                     }
                 }},
                {CommunitySet::COMBAT,
                 [](World& world, const GameConfig&) {
                     for (uint8_t id: world.get_player_ids()) {
                         Player& player = world.get_player(id);
                         const uint16_t max_health =
                                 player.get_max_health() + player.get_max_health() / 4;
                         player.set_max_health(max_health);
                         player.set_health(player.get_health() + player.get_health() / 4);
                         const uint32_t max_energy =
                                 static_cast<uint32_t>(player.get_max_energy()) * 125u / 100u;
                         player.set_max_energy(static_cast<uint16_t>(max_energy));
                         const uint32_t energy =
                                 static_cast<uint32_t>(player.get_energy()) * 125u / 100u;
                         player.set_energy(static_cast<uint16_t>(energy));
                     }
                 }},
                {CommunitySet::MONEY,
                 [](World& world, const GameConfig&) { world.activate_market_rewards(); }}} {}

void CommunitySetRewards::apply(World& world, CommunitySet set, const GameConfig& config) const {
    const auto it = rewards.find(set);
    if (it != rewards.end()) {
        it->second(world, config);
    }
}
