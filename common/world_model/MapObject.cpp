#include "world_model/MapObject.h"

namespace worldmodel {

bool MapObject::hitsDoor(TilePos pos) const {
    return door.has_value() && pos.row == door->row && pos.column >= door->column &&
           pos.column < door->column + doorWidth;
}

TileRect MapObject::footprint() const { return TileRect{cell, width, height}; }

}  // namespace worldmodel
