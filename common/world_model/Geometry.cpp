#include "world_model/Geometry.h"

namespace worldmodel {

bool TileRect::contains(TilePos cell) const {
    return width > 0 && height > 0 && cell.column >= origin.column &&
           cell.column < origin.column + width && cell.row >= origin.row &&
           cell.row < origin.row + height;
}

bool TileRect::intersects(const TileRect& other) const {
    if (width <= 0 || height <= 0 || other.width <= 0 || other.height <= 0) {
        return false;
    }
    return origin.column + width > other.origin.column &&
           origin.column < other.origin.column + other.width &&
           origin.row + height > other.origin.row && origin.row < other.origin.row + other.height;
}

bool TilePos::operator<(const TilePos& other) const {
    if (row != other.row) {
        return row < other.row;
    }
    return column < other.column;
}

bool TileRect::withinRange(TilePos point, int ring) const {
    return TileRect{{origin.column - ring, origin.row - ring}, width + 2 * ring, height + 2 * ring}
            .contains(point);
}

}  // namespace worldmodel
