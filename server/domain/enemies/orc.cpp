#include "orc.h"

#include <cstdint>

#include "../map/world.h"

// Placeholders de balance (dificultad media). Ajustables.
#define kGoldDropPercent 30
// Particularidad del orco: baja a propósito porque no revive.
#define kSilverDropPercent 20

Orc::Orc(uint16_t x, uint16_t y, const GameConfig& config): Orc(x, y, kSilverDropPercent, config) {}

Orc::Orc(uint16_t x, uint16_t y, uint8_t silver_drop_percent, const GameConfig& config):
        Enemy(x, y, config.enemies.orc.health, config.enemies.orc.damage, kGoldDropPercent, config),
        silver_drop_percent(silver_drop_percent) {}

std::string Orc::kind_name() const { return "orc"; }

void Orc::on_death(World& w) { this->drop_orb(w, ItemID::SILVER_ORB, this->silver_drop_percent); }
