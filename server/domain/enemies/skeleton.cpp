#include "skeleton.h"

#include <cstdint>

#include "../map/world.h"

// Placeholders de balance (dificultad baja). Ajustables.
// 15 ticks de CreatureTick (~4 s c/u) ≈ 60 s hasta el revive.
#define kReviveTicks 15
// Bajo a propósito: revive, así que con más probabilidad sería granja de oro.
#define kGoldDropPercent 20

Skeleton::Skeleton(uint16_t x, uint16_t y, const GameConfig& config):
        Enemy(x, y, config.enemies.skeleton.health, config.enemies.skeleton.damage,
              kGoldDropPercent, config) {}

std::string Skeleton::kind_name() const { return "skeleton"; }

void Skeleton::on_death(World& /*w*/) {
    // Particularidad del esqueleto: no se retira del mundo, revive con vida
    // llena cuando update() se acaba el contador.
    this->ticks_to_revive = kReviveTicks;
}
