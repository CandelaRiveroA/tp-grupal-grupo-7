#include "game/WireTranslator.h"

namespace game {

WireTranslator::WireTranslator():
        resourceStates_{{ResourceDamage::Intact, world::ResourceState::Intact},
                        {ResourceDamage::Cracked, world::ResourceState::Cracked},
                        {ResourceDamage::Broken, world::ResourceState::Broken}},
        // Una fila por consecuencia; Blood es el charco de sangre que manda
        // el server (la vampira revive de ahí).
        groundConsequences_{{GroundEffect::Watered, world::GroundConsequence::Watered},
                            {GroundEffect::Blood, world::GroundConsequence::Blood},
                            {GroundEffect::Dug, world::GroundConsequence::Dug}},
        creatureKinds_{{"chicken", world::CreatureKind::Chicken},
                       {"cow", world::CreatureKind::Cow},
                       {"skeleton", world::CreatureKind::Skeleton},
                       {"orc", world::CreatureKind::Orc},
                       {"vampire", world::CreatureKind::Vampire},
                       // La vampira no tiene hoja propia: se dibuja como el vampiro.
                       {"vampiress", world::CreatureKind::Vampire},
                       {"skull", world::CreatureKind::Skull},
                       {"skull_fire", world::CreatureKind::SkullFire},
                       {"skull_fire_green", world::CreatureKind::SkullFireGreen}},
        marketSides_{{ServerMarketSide::Sells, world::MarketSide::Sells},
                     {ServerMarketSide::Buys, world::MarketSide::Buys}},
        enemyActions_{{EnemyAction::Idle, world::ActionKind::Idle},
                      {EnemyAction::Attack, world::ActionKind::Attack},
                      {EnemyAction::Damage, world::ActionKind::Damage}} {}

world::CropQuality WireTranslator::quality(const uint8_t wire) const {
    if (wire >= 1 && wire <= 5) {
        return static_cast<world::CropQuality>(wire - 1);
    }
    return world::CropQuality::Base;
}

world::ResourceState WireTranslator::resourceState(const ResourceDamage damage) const {
    const auto it = resourceStates_.find(damage);
    return it != resourceStates_.end() ? it->second : world::ResourceState::Intact;
}

world::GroundConsequence WireTranslator::groundConsequence(const GroundEffect effect) const {
    const auto it = groundConsequences_.find(effect);
    return it != groundConsequences_.end() ? it->second : world::GroundConsequence::Dug;
}

world::MarketSide WireTranslator::marketSide(const ServerMarketSide side) const {
    return marketSides_.at(side);
}

world::ActionKind WireTranslator::enemyAction(const EnemyAction action) const {
    return enemyActions_.at(action);
}

std::optional<world::ItemKind> WireTranslator::toolKind(const std::string& contentId) const {
    return contentIds_.itemKindFor(contentId);
}

std::optional<world::CreatureKind> WireTranslator::creatureKind(const std::string& kind) const {
    const auto it = creatureKinds_.find(kind);
    return it != creatureKinds_.end() ? std::optional<world::CreatureKind>(it->second)
                                      : std::nullopt;
}

world::Direction WireTranslator::direction(const ::Direction wire) const {
    return wireDirections_.fromWire(wire);
}

ViewInventorySlot WireTranslator::inventorySlot(const ServerInventorySlot& slot) const {
    ViewInventorySlot view{slot.slot, slot.content_id, slot.count, slot.tradable};
    // La calidad viaja en ServerInventorySlot.quality (1..5 BASE..PERFECT,
    // como ServerCrop): se traduce al enum del cliente y el HUD dibuja el
    // sprite de esa calidad.
    view.quality = quality(slot.quality);
    if (slot.footprint_columns > 0 && slot.footprint_rows > 0) {
        view.footprint = world::GridSpan{slot.footprint_columns, slot.footprint_rows};
    }
    if (slot.side_footprint_columns > 0 && slot.side_footprint_rows > 0) {
        view.sideFootprint = world::GridSpan{slot.side_footprint_columns, slot.side_footprint_rows};
    }
    return view;
}

world::MarketOffer WireTranslator::marketOffer(const ServerMarketOffer& offer) const {
    world::MarketOffer result;
    result.merchantId = offer.merchant_id;
    for (const ServerMarketEntry& entry: offer.entries) {
        world::MarketEntry marketEntry;
        marketEntry.contentId = entry.content_id;
        marketEntry.label = entry.label;
        marketEntry.side = marketSide(entry.side);
        marketEntry.price = entry.has_price ? std::optional<int>(entry.price) : std::nullopt;
        if (entry.quality != 0) {
            marketEntry.quality = quality(entry.quality);
        }
        result.entries.push_back(std::move(marketEntry));
    }
    return result;
}

}  // namespace game
