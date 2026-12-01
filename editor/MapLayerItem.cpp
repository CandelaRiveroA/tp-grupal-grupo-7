#include "MapLayerItem.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <algorithm>
#include <cmath>

#include "world_model/Map.h"

#include "CanvasToolState.h"
#include "EditorWorldDocument.h"
#include "TilesetCache.h"

MapLayerItem::MapLayerItem(const EditorWorldDocument& document, const CanvasToolState& toolState,
                           const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                           const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig):
        document_(document),
        toolState_(toolState),
        tilesets_(tilesets),
        overlayPainter_(document.rules(), markerSprites, uiConfig),
        previewPainter_(catalog, document.rules(), tilesets, markerSprites, uiConfig) {}

void MapLayerItem::setShowCollision(bool show) {
    if (showCollision_ == show) {
        return;
    }
    showCollision_ = show;
    update();
}

void MapLayerItem::onMapChanged() {
    prepareGeometryChange();
    invalidateStaticCache();
}

void MapLayerItem::invalidateStaticCache() {
    staticCacheDirty_ = true;
    update();
}

QRectF MapLayerItem::boundingRect() const {
    const worldmodel::Map* map = document_.activeMap();
    if (map == nullptr || !map->hasValidDimensions() || map->tileSize <= 0) {
        return QRectF();
    }
    return QRectF(0, 0, map->width * map->tileSize, map->height * map->tileSize);
}

void MapLayerItem::ensureStaticCache(const worldmodel::Map& map) {
    const QSize targetSize(map.width * map.tileSize, map.height * map.tileSize);
    if (!staticCacheDirty_ && staticCache_.size() == targetSize) {
        return;
    }
    staticCache_ = QPixmap(targetSize);
    staticCache_.fill(Qt::transparent);
    QPainter cachePainter(&staticCache_);
    worldPainter_.paintWorldLayers(&cachePainter, map, tilesets_);
    staticCacheDirty_ = false;
}

void MapLayerItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget*) {
    const worldmodel::Map* map = document_.activeMap();
    if (map == nullptr || !map->hasValidDimensions() || map->tileSize <= 0) {
        return;
    }

    const int ts = map->tileSize;
    const QRectF exposed = option->exposedRect;
    const int minCol = std::max(0, static_cast<int>(std::floor(exposed.left() / ts)));
    const int maxCol = std::min(map->width - 1, static_cast<int>(std::floor(exposed.right() / ts)));
    const int minRow = std::max(0, static_cast<int>(std::floor(exposed.top() / ts)));
    const int maxRow =
            std::min(map->height - 1, static_cast<int>(std::floor(exposed.bottom() / ts)));
    if (minCol > maxCol || minRow > maxRow) {
        return;
    }

    ensureStaticCache(*map);
    const QRect blitRect(minCol * ts, minRow * ts, (maxCol - minCol + 1) * ts,
                         (maxRow - minRow + 1) * ts);
    painter->drawPixmap(blitRect, staticCache_, blitRect);

    const worldmodel::TileRect visibleRect{
            {minCol, minRow}, maxCol - minCol + 1, maxRow - minRow + 1};
    overlayPainter_.paintOverlays(painter, *map, document_.doorPortalAreas(),
                                  document_.arrivalAreas(), visibleRect, showCollision_);
    previewPainter_.paintPreview(painter, *map, toolState_, boundingRect());
}
