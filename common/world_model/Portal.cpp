#include "world_model/Portal.h"

namespace worldmodel {

TileRect Portal::footprint() const { return TileRect{cell, width, height}; }

}  // namespace worldmodel
