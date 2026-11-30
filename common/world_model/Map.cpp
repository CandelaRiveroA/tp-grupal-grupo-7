#include "world_model/Map.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace worldmodel {

bool Map::hasValidDimensions() const { return width > 0 && height > 0; }

std::size_t Map::cellCount() const {
    if (!hasValidDimensions()) {
        return 0;
    }
    return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
}

bool Map::contains(TilePos pos) const {
    return pos.column >= 0 && pos.row >= 0 && pos.column < width && pos.row < height;
}

bool Map::fits(TilePos origin, int rectWidth, int rectHeight) const {
    return rectWidth > 0 && rectHeight > 0 && origin.column >= 0 && origin.row >= 0 &&
           origin.column + rectWidth <= width && origin.row + rectHeight <= height;
}

std::size_t Map::cellIndex(TilePos pos) const {
    return static_cast<std::size_t>(pos.row) * static_cast<std::size_t>(width) +
           static_cast<std::size_t>(pos.column);
}

bool Map::isWalkable(TilePos pos) const {
    if (!contains(pos)) {
        return false;
    }
    const std::size_t index = cellIndex(pos);
    if (index >= collision.size()) {
        return false;
    }
    return !collision[index];
}

bool Map::isAreaWalkable(TilePos origin, int rectWidth, int rectHeight) const {
    if (!fits(origin, rectWidth, rectHeight)) {
        return false;
    }
    for (int row = 0; row < rectHeight; ++row) {
        for (int col = 0; col < rectWidth; ++col) {
            if (!isWalkable({origin.column + col, origin.row + row})) {
                return false;
            }
        }
    }
    return true;
}

void Map::applyObjectCollision(const MapObject& object, std::vector<bool>& composed) const {
    if (object.width <= 0 || object.height <= 0) {
        return;
    }
    const std::size_t gridCells =
            static_cast<std::size_t>(object.width) * static_cast<std::size_t>(object.height);
    const bool hasGrid = object.collisionGrid.size() == gridCells;
    if (!hasGrid && !object.blocked) {
        return;
    }
    for (int row = 0; row < object.height; ++row) {
        for (int column = 0; column < object.width; ++column) {
            if (hasGrid) {
                const std::size_t cell =
                        static_cast<std::size_t>(row) * static_cast<std::size_t>(object.width) +
                        static_cast<std::size_t>(column);
                if (!object.collisionGrid[cell]) {
                    continue;
                }
            }
            const TilePos pos{object.cell.column + column, object.cell.row + row};
            if (!contains(pos)) {
                continue;
            }
            const std::size_t index = cellIndex(pos);
            if (index < composed.size()) {
                composed[index] = true;
            }
        }
    }
}

int Map::countObjects(ObjectRole role) const { return countObjectsBefore(role, objects.size()); }

int Map::countObjectsBefore(ObjectRole role, std::size_t index) const {
    const auto end = objects.begin() + static_cast<std::ptrdiff_t>(std::min(index, objects.size()));
    return static_cast<int>(std::count_if(
            objects.begin(), end, [role](const MapObject& object) { return object.role == role; }));
}

std::vector<bool> Map::composeCollision() const {
    std::vector<bool> composed = baseCollision;
    for (const MapObject& object: objects) {
        applyObjectCollision(object, composed);
    }
    return composed;
}

void Map::rebuildCollision() { collision = composeCollision(); }

}  // namespace worldmodel
