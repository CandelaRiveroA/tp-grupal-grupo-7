#include "WorldPainter.h"

#include <QPainter>
#include <cstddef>
#include <vector>

#include "world_model/Map.h"
#include "world_model/MapObject.h"

#include "TilesetCache.h"

void WorldPainter::drawGridLayer(QPainter* painter, const worldmodel::Map& map,
                                 const TilesetCache& tilesets, const worldmodel::TileGrid& grid,
                                 int ts) {
    for (int row = 0; row < map.height; ++row) {
        for (int col = 0; col < map.width; ++col) {
            const std::size_t idx = map.cellIndex({col, row});
            if (idx < grid.size() && grid[idx].has_value()) {
                painter->drawPixmap(col * ts, row * ts, tilesets.tilePixmap(*grid[idx]));
            }
        }
    }
}

void WorldPainter::drawObjectList(QPainter* painter, const TilesetCache& tilesets, int ts,
                                  const std::vector<const worldmodel::MapObject*>& objects) {
    for (const worldmodel::MapObject* obj: objects) {
        painter->drawPixmap(obj->cell.column * ts, obj->cell.row * ts,
                            tilesets.tilePixmap(obj->tile, obj->width, obj->height));
    }
}

void WorldPainter::paintWorldLayers(QPainter* painter, const worldmodel::Map& map,
                                    const TilesetCache& tilesets) {
    const int ts = map.tileSize;

    std::vector<const worldmodel::MapObject*> decorations;
    std::vector<const worldmodel::MapObject*> buildings;
    for (const auto& obj: map.objects) {
        if (obj.role == worldmodel::ObjectRole::Decoration) {
            decorations.push_back(&obj);
        } else {
            buildings.push_back(&obj);
        }
    }

    drawGridLayer(painter, map, tilesets, map.ground, ts);
    drawGridLayer(painter, map, tilesets, map.paths, ts);
    drawObjectList(painter, tilesets, ts, decorations);
    drawGridLayer(painter, map, tilesets, map.front, ts);
    drawObjectList(painter, tilesets, ts, buildings);
}
