#include "game/NightLight.h"

#include <utility>

namespace game {

NightLight::NightLight(world::MapIdSet unlitMaps): unlitMaps_(std::move(unlitMaps)) {}

double NightLight::intensityAt(const std::string& mapId, const double nightFactor) const {
    return unlitMaps_.contains(mapId) ? 0.0 : nightFactor;
}

}  // namespace game
