#pragma once

#include <QPixmap>
#include <vector>

#include "world_model/Geometry.h"

class EditorUiConfig;
class MarkerSprites;
class QColor;
class QPainter;

namespace worldmodel {
struct Map;
class MapRules;
}  // namespace worldmodel

// Dibuja las capas de edicion del mapa (marcadores, portales, llegadas, grilla y colision).
// Solo pinta lo que recibe: las areas de puertas y llegadas las decide EditorWorldDocument.
class MapOverlayPainter {
public:
    MapOverlayPainter(const worldmodel::MapRules& rules, const MarkerSprites& markerSprites,
                      const EditorUiConfig& uiConfig);

    void paintOverlays(QPainter* painter, const worldmodel::Map& map,
                       const std::vector<worldmodel::TileRect>& doorPortalAreas,
                       const std::vector<worldmodel::TileRect>& arrivalAreas,
                       const worldmodel::TileRect& visibleRect, bool showCollision) const;

private:
    void drawMarkers(QPainter* painter, const worldmodel::Map& map,
                     const worldmodel::TileRect& visibleRect) const;
    // Recuadro relleno con el sprite repetido en cada celda de las areas visibles.
    static void drawSpriteAreas(QPainter* painter, int ts,
                                const std::vector<worldmodel::TileRect>& areas,
                                const worldmodel::TileRect& visibleRect, const QPixmap& sprite,
                                const QColor& border, const QColor& fill);
    void drawCellGrid(QPainter* painter, int ts, const worldmodel::TileRect& visibleRect) const;
    void drawCollisionOverlay(QPainter* painter, const worldmodel::Map& map,
                              const worldmodel::TileRect& visibleRect) const;

    const worldmodel::MapRules& rules_;
    const MarkerSprites& markerSprites_;
    const EditorUiConfig& uiConfig_;
    QPixmap portalSprite_;
    QPixmap arrivalSprite_;
};
