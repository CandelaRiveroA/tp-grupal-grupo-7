#include "world_model/Tile.h"

#include <string>

namespace worldmodel {

std::string TileRef::key() const {
    return tileset + ":" + std::to_string(column) + "," + std::to_string(row);
}

}  // namespace worldmodel
