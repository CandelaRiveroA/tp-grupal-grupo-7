#ifndef TOWN_H
#define TOWN_H

#include <cstdint>
#include <memory>
#include <vector>

#include "../../game_config.h"
#include "../npc/merchant.h"
#include "world_model/Marker.h"

#include "scene.h"

class Town: public Scene {
private:
    const GameConfig* config_;

public:
    explicit Town(uint16_t width = 16, uint16_t height = 12,
                  const GameConfig& config = GameConfig::defaults());
    ~Town() override = default;

    void place_default_merchants();
    static std::unique_ptr<Merchant> make_merchant(
            worldmodel::MarkerKind kind, uint16_t x, uint16_t y,
            const GameConfig& config = GameConfig::defaults());
};

#endif  // TOWN_H
