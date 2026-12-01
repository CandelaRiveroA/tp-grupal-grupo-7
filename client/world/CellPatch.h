#pragma once

#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "world/Grid.h"

namespace world {

class CellPatch {
public:
    explicit CellPatch(const std::vector<GridCell>& cells);

    bool contains(const GridCell& cell) const;

    std::uint8_t maskAt(const GridCell& cell) const;

private:
    std::set<std::pair<int, int>> cells_;
};

}  // namespace world
