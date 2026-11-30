#pragma once

#include "world_model/Geometry.h"

namespace worldmodel {

// Limites de cupo, formato y estructura fija del mundo.
constexpr int kFormatVersion = 1;
constexpr int kMinPlayers = 1;
constexpr int kMaxPlayers = 4;
constexpr int kDungeonLevels = 10;
constexpr TilePos kDefaultCabinBedCell{2, 7};

// Ids canonicos de los exteriores fijos.
constexpr const char* kFarmMapId = "farm";
constexpr const char* kTownMapId = "town";

}  // namespace worldmodel
