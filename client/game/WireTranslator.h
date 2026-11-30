#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "common/common_command.h"
#include "common/common_server_status.h"
#include "game/LocalWorldView.h"
#include "world/ContentIds.h"
#include "world/CreatureKindNames.h"
#include "world/MarketOffer.h"
#include "world/WireDirections.h"

namespace game {

// El vocabulario del protocolo traducido al de la vista. Es el único lugar
// que conoce las tablas protocolo -> cliente (convención §4: diccionarios
// miembro, inicializados en el constructor).
class WireTranslator {
public:
    WireTranslator();

    // El protocolo manda calidades 1..5 (BASE..PERFECT), alineadas con
    // CropQuality (0..4). 0 o fuera de rango -> Base.
    world::CropQuality quality(uint8_t wire) const;

    // Estado de daño -> estado visible. Lo que no llega a ser el golpe
    // final cae en Intact (seguro ante wire roto).
    world::ResourceState resourceState(ResourceDamage damage) const;

    world::GroundConsequence groundConsequence(GroundEffect effect) const;

    world::MarketSide marketSide(ServerMarketSide side) const;

    world::ActionKind enemyAction(EnemyAction action) const;

    // Contenido equipado (inventory.toml) -> herramienta. Sin fila = nullopt
    // (manos o producto).
    std::optional<world::ItemKind> toolKind(const std::string& contentId) const;

    // Vocabulario kind del servidor -> CreatureKind: el de characters.toml
    // más los alias del protocolo.
    std::optional<world::CreatureKind> creatureKind(const std::string& kind) const;

    world::Direction direction(::Direction wire) const;

    ViewInventorySlot inventorySlot(const ServerInventorySlot& slot) const;

    world::MarketOffer marketOffer(const ServerMarketOffer& offer) const;

private:
    std::map<ResourceDamage, world::ResourceState> resourceStates_;
    std::map<GroundEffect, world::GroundConsequence> groundConsequences_;
    // Vocabulario común de criaturas (el de los TOML) y los alias propios
    // del protocolo.
    world::CreatureKindNames creatureNames_;
    std::map<std::string, world::CreatureKind> creatureAliases_;
    std::map<ServerMarketSide, world::MarketSide> marketSides_;
    std::map<EnemyAction, world::ActionKind> enemyActions_;
    world::ContentIds contentIds_;
    world::WireDirections wireDirections_;
};

}  // namespace game
