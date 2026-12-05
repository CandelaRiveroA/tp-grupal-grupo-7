#ifndef POTATO_H
#define POTATO_H

#include "../../game_config.h"

#include "crop.h"

class Potato: public Crop {
public:
    Potato(uint16_t x, uint16_t y, const GameConfig& config = GameConfig::defaults());
    ~Potato() override = default;

    void harvest(Player& p, World& w) override;
};

#endif  // POTATO_H
