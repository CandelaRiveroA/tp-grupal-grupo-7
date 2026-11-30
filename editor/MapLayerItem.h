#pragma once

#include <QGraphicsItem>
#include <QPixmap>

#include "MapOverlayPainter.h"
#include "ToolPreviewPainter.h"
#include "WorldPainter.h"

class CanvasToolState;
class EditorUiConfig;
class EditorWorldDocument;
class MarkerSprites;
class QPainter;
class QStyleOptionGraphicsItem;
class QWidget;
class TilesetCache;

namespace worldmodel {
class PrefabCatalog;
}

// Item grafico que compone el cache estatico de capas del mapa y sus overlays.
class MapLayerItem: public QGraphicsItem {
public:
    MapLayerItem(const EditorWorldDocument& document, const CanvasToolState& toolState,
                 const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                 const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig);

    void setShowCollision(bool show);
    void onMapChanged();
    void invalidateStaticCache();

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    void ensureStaticCache(const worldmodel::Map& map);

    const EditorWorldDocument& document_;
    const CanvasToolState& toolState_;
    const TilesetCache& tilesets_;
    WorldPainter worldPainter_;
    MapOverlayPainter overlayPainter_;
    ToolPreviewPainter previewPainter_;
    QPixmap staticCache_;
    bool staticCacheDirty_ = true;
    bool showCollision_ = false;
};
