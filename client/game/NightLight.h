#pragma once

#include <string>

#include "world/MapIdSet.h"

namespace game {

class NightLight {
public:
    explicit NightLight(world::MapIdSet unlitMaps);

    double intensityAt(const std::string& mapId, double nightFactor) const;

private:
    world::MapIdSet unlitMaps_;
};

}  // namespace game
