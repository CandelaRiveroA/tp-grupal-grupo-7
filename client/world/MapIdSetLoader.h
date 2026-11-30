#pragma once

#include <string>

#include "world/MapIdSet.h"

namespace world {

class MapIdSetLoader {
public:
    MapIdSet loadFromFile(const std::string& path, const std::string& table) const;
};

}  // namespace world
