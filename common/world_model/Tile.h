#pragma once

#include <optional>
#include <string>
#include <vector>

namespace worldmodel {

struct TilesetDef {
    std::string image;
    int cellWidth = 0;
    int cellHeight = 0;

    bool operator==(const TilesetDef& other) const = default;
};

struct TileRef {
    std::string tileset;
    int column = 0;
    int row = 0;

    std::string key() const;

    bool operator==(const TileRef& other) const = default;
};

using TileGrid = std::vector<std::optional<TileRef>>;

}  // namespace worldmodel
