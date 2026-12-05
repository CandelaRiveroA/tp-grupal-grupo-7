#ifndef VAMPIRESS_H
#define VAMPIRESS_H

#include "../../game_config.h"

#include "vampire.h"

// Variante rápida de la pareja: más frágil y con menos daño, pero dos
// acciones por tick. Su frenesí duplica la velocidad, no el daño.
class Vampiress: public Vampire {
public:
    explicit Vampiress(uint16_t x, uint16_t y, const GameConfig& config = GameConfig::defaults());
    std::string kind_name() const override;
    ~Vampiress() override = default;

    void enter_frenzy() override;
};

#endif  // VAMPIRESS_H
