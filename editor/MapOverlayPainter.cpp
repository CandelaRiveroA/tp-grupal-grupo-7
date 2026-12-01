#include "MapOverlayPainter.h"

#include <QColor>
#include <QPainter>
#include <QPen>
#include <QRect>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

#include "world_model/Map.h"
#include "world_model/MapRules.h"

#include "EditorUiConfig.h"
#include "MarkerSprites.h"

MapOverlayPainter::MapOverlayPainter(const worldmodel::MapRules& rules,
                                     const MarkerSprites& markerSprites,
                                     const EditorUiConfig& uiConfig):
        rules_(rules),
        markerSprites_(markerSprites),
        uiConfig_(uiConfig),
        portalSprite_(uiConfig.portalSpritePath()),
        arrivalSprite_(uiConfig.portalArrivalSpritePath()) {}

void MapOverlayPainter::paintOverlays(QPainter* painter, const worldmodel::Map& map,
                                      const std::vector<worldmodel::TileRect>& doorPortalAreas,
                                      const std::vector<worldmodel::TileRect>& arrivalAreas,
                                      const worldmodel::TileRect& visibleRect,
                                      bool showCollision) const {
    const int ts = map.tileSize;
    const auto& colors = uiConfig_.colors();
    drawMarkers(painter, map, visibleRect);
    std::vector<worldmodel::TileRect> portalAreas;
    portalAreas.reserve(map.portals.size());
    std::transform(map.portals.begin(), map.portals.end(), std::back_inserter(portalAreas),
                   [](const worldmodel::Portal& portal) { return portal.footprint(); });
    drawSpriteAreas(painter, ts, portalAreas, visibleRect, portalSprite_, colors.portalBorder,
                    colors.portalFill);
    drawSpriteAreas(painter, ts, doorPortalAreas, visibleRect, portalSprite_, colors.portalBorder,
                    colors.portalFill);
    drawSpriteAreas(painter, ts, arrivalAreas, visibleRect, arrivalSprite_, colors.arrivalBorder,
                    colors.arrivalFill);
    painter->setBrush(Qt::NoBrush);
    drawCellGrid(painter, ts, visibleRect);
    if (showCollision) {
        drawCollisionOverlay(painter, map, visibleRect);
    }
}

void MapOverlayPainter::drawMarkers(QPainter* painter, const worldmodel::Map& map,
                                    const worldmodel::TileRect& visibleRect) const {
    const int ts = map.tileSize;
    painter->setPen(QPen(uiConfig_.colors().markerBorder, 0));
    painter->setBrush(Qt::NoBrush);
    for (const auto& marker: map.markers) {
        const worldmodel::TileRect area = rules_.markerArea(marker.kind, marker.cell);
        if (area.intersects(visibleRect)) {
            const QRect rect(area.origin.column * ts, area.origin.row * ts, area.width * ts,
                             area.height * ts);
            painter->drawPixmap(rect, markerSprites_.sprite(marker.kind));
            painter->drawRect(rect);
        }
    }
}

void MapOverlayPainter::drawSpriteAreas(QPainter* painter, int ts,
                                        const std::vector<worldmodel::TileRect>& areas,
                                        const worldmodel::TileRect& visibleRect,
                                        const QPixmap& sprite, const QColor& border,
                                        const QColor& fill) {
    for (const worldmodel::TileRect& area: areas) {
        if (!area.intersects(visibleRect)) {
            continue;
        }
        const worldmodel::TilePos origin = area.origin;
        painter->setPen(QPen(border, 0));
        painter->setBrush(fill);
        painter->drawRect(origin.column * ts, origin.row * ts, area.width * ts, area.height * ts);
        for (int r = 0; r < area.height; ++r) {
            for (int c = 0; c < area.width; ++c) {
                painter->drawPixmap(QRect((origin.column + c) * ts, (origin.row + r) * ts, ts, ts),
                                    sprite);
            }
        }
    }
}

void MapOverlayPainter::drawCellGrid(QPainter* painter, int ts,
                                     const worldmodel::TileRect& visibleRect) const {
    painter->setPen(QPen(uiConfig_.colors().gridLine, 0));
    const int minCol = visibleRect.origin.column;
    const int minRow = visibleRect.origin.row;
    const int endCol = minCol + visibleRect.width;
    const int endRow = minRow + visibleRect.height;
    for (int col = minCol; col <= endCol; ++col) {
        painter->drawLine(col * ts, minRow * ts, col * ts, endRow * ts);
    }
    for (int row = minRow; row <= endRow; ++row) {
        painter->drawLine(minCol * ts, row * ts, endCol * ts, row * ts);
    }
}

void MapOverlayPainter::drawCollisionOverlay(QPainter* painter, const worldmodel::Map& map,
                                             const worldmodel::TileRect& visibleRect) const {
    const int ts = map.tileSize;
    const auto& colors = uiConfig_.colors();
    const int endCol = visibleRect.origin.column + visibleRect.width;
    const int endRow = visibleRect.origin.row + visibleRect.height;
    for (int row = visibleRect.origin.row; row < endRow; ++row) {
        for (int col = visibleRect.origin.column; col < endCol; ++col) {
            const std::size_t idx = map.cellIndex({col, row});
            const bool base = idx < map.baseCollision.size() && map.baseCollision[idx];
            const bool total = idx < map.collision.size() && map.collision[idx];
            if (base) {
                painter->fillRect(col * ts, row * ts, ts, ts, colors.collisionBase);
            } else if (total) {
                painter->fillRect(col * ts, row * ts, ts, ts, colors.collisionObject);
            }
        }
    }
}
