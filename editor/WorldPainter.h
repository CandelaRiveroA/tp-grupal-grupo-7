#pragma once

#include <vector>

#include "world_model/Tile.h"

class QPainter;
class TilesetCache;

namespace worldmodel {
struct Map;
struct MapObject;
}  // namespace worldmodel

// Dibuja todas las capas de un mapa (suelo, caminos, objetos y frente) en orden Z.
class WorldPainter {
public:
    static void paintWorldLayers(QPainter* painter, const worldmodel::Map& map,
                                 const TilesetCache& tilesets);

private:
    static void drawGridLayer(QPainter* painter, const worldmodel::Map& map,
                              const TilesetCache& tilesets, const worldmodel::TileGrid& grid,
                              int ts);
    static void drawObjectList(QPainter* painter, const TilesetCache& tilesets, int ts,
                               const std::vector<const worldmodel::MapObject*>& objects);
};
