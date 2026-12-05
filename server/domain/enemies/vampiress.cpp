#include "vampiress.h"

#include <cstdint>

// Placeholders de balance (dificultad alta, variante rápida). Ajustables.
#define kGoldDropPercent 40
#define kSpeed 2
// Multiplicador que aplica el frenesí a la habilidad especial.
#define kFrenzyMultiplier 2

Vampiress::Vampiress(uint16_t x, uint16_t y, const GameConfig& config):
        Vampire(x, y, config.enemies.vampiress.health, config.enemies.vampiress.damage,
                kGoldDropPercent, kSpeed, config) {}

std::string Vampiress::kind_name() const { return "vampiress"; }

void Vampiress::enter_frenzy() { this->speed_frenzy = kFrenzyMultiplier; }
