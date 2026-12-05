#ifndef GREEN_ONION_H
#define GREEN_ONION_H

#include "../../game_config.h"

#include "crop.h"

class GreenOnion: public Crop {
public:
    GreenOnion(uint16_t x, uint16_t y, const GameConfig& config = GameConfig::defaults());
    ~GreenOnion() override = default;

    void harvest(Player& p, World& w) override;
};

#endif  // GREEN_ONION_H
