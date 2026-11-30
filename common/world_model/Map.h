#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "world_model/Geometry.h"
#include "world_model/MapObject.h"
#include "world_model/Marker.h"
#include "world_model/Portal.h"
#include "world_model/Tile.h"

namespace worldmodel {

enum class MapKind {
    Farm,
    Town,
    Cabin,
    Carpentry,
    Blacksmith,
    GeneralStore,
    Ranch,
    Barn,
    Dungeon,
};

struct Map {
    std::string id;
    MapKind kind = MapKind::Farm;
    int level = 0;  // solo Dungeon: 1..10 en obligatorios; resto: 0
    int width = 0;
    int height = 0;
    int tileSize = 16;
    std::vector<bool> baseCollision;
    std::vector<bool> collision;
    TileGrid ground;
    TileGrid paths;
    TileGrid front;
    std::vector<MapObject> objects;
    std::vector<Marker> markers;
    std::vector<Portal> portals;

    bool hasValidDimensions() const;
    std::size_t cellCount() const;
    bool contains(TilePos pos) const;
    bool fits(TilePos origin, int rectWidth, int rectHeight) const;
    std::size_t cellIndex(TilePos pos) const;
    bool isWalkable(TilePos pos) const;
    bool isAreaWalkable(TilePos origin, int rectWidth, int rectHeight) const;
    int countObjects(ObjectRole role) const;
    // Cantidad de objetos con `role` en objects[0, index).
    int countObjectsBefore(ObjectRole role, std::size_t index) const;
    std::vector<bool> composeCollision() const;  // no muta
    void rebuildCollision();                     // collision = composeCollision()

private:
    void applyObjectCollision(const MapObject& object, std::vector<bool>& composed) const;
};

}  // namespace worldmodel
