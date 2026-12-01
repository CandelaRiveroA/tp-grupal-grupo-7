#pragma once

#include <cstddef>
#include <map>

#include "world_model/Geometry.h"
#include "world_model/Marker.h"
#include "world_model/Portal.h"

#include "CanvasToolState.h"

class EditorUiConfig;
class MarkerSprites;
class QBrush;
class QColor;
class QPainter;
class QPixmap;
class QRect;
class QRectF;
class TilesetCache;

namespace worldmodel {
struct Map;
class MapRules;
class PrefabCatalog;
}  // namespace worldmodel

// Dibuja la previsualizacion de la herramienta activa bajo el cursor (fantasmas y recuadros).
class ToolPreviewPainter {
public:
    ToolPreviewPainter(const worldmodel::PrefabCatalog& catalog, const worldmodel::MapRules& rules,
                       const TilesetCache& tilesets, const MarkerSprites& markerSprites,
                       const EditorUiConfig& uiConfig);

    void paintPreview(QPainter* painter, const worldmodel::Map& map, const CanvasToolState& state,
                      const QRectF& bounds) const;

private:
    // Cada dibujante valida sus propias precondiciones (prefab elegido, indice vigente, ...).
    using PreviewDrawer = void (ToolPreviewPainter::*)(QPainter* painter,
                                                       const worldmodel::Map& map,
                                                       const CanvasToolState& state) const;
    using MovePreviewDrawer = void (ToolPreviewPainter::*)(QPainter* painter,
                                                           const worldmodel::Map& map,
                                                           const CanvasToolState& state,
                                                           std::size_t index) const;

    void drawPrefabPreview(QPainter* painter, const worldmodel::Map& map,
                           const CanvasToolState& state) const;
    void drawMarkerPreview(QPainter* painter, const worldmodel::Map& map,
                           worldmodel::TilePos hoverCell, worldmodel::MarkerKind kind) const;
    void drawMovePreview(QPainter* painter, const worldmodel::Map& map,
                         const CanvasToolState& state) const;
    void drawMoveObjectPreview(QPainter* painter, const worldmodel::Map& map,
                               const CanvasToolState& state, std::size_t index) const;
    void drawMoveMarkerPreview(QPainter* painter, const worldmodel::Map& map,
                               const CanvasToolState& state, std::size_t index) const;
    void drawMovePortalPreview(QPainter* painter, const worldmodel::Map& map,
                               const CanvasToolState& state, std::size_t index) const;
    void drawPlacePortalPreview(QPainter* painter, const worldmodel::Map& map,
                                const CanvasToolState& state) const;
    void drawPickTargetPreview(QPainter* painter, const worldmodel::Map& map,
                               const CanvasToolState& state) const;
    void drawPortalPreviewBox(QPainter* painter, int ts, worldmodel::TilePos hoverCell,
                              worldmodel::PortalKind kind, int width, int height) const;
    // Fantasma de previsualizacion: sprite semitransparente y marco encima.
    void drawGhost(QPainter* painter, const QPixmap& sprite, const QRect& spriteTarget,
                   const QRect& frame, const QColor& border, const QBrush& fill) const;

    const worldmodel::PrefabCatalog& catalog_;
    const worldmodel::MapRules& rules_;
    const TilesetCache& tilesets_;
    const MarkerSprites& markerSprites_;
    const EditorUiConfig& uiConfig_;
    std::map<EditorTool, PreviewDrawer> previewDrawers_;
    std::map<EntityKind, MovePreviewDrawer> movePreviewDrawers_;
};
