#include "ToolPreviewPainter.h"

#include <QBrush>
#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <functional>
#include <optional>

#include "world_model/Map.h"
#include "world_model/MapRules.h"
#include "world_model/PrefabCatalog.h"

#include "EditorUiConfig.h"
#include "MarkerSprites.h"
#include "TilesetCache.h"

ToolPreviewPainter::ToolPreviewPainter(const worldmodel::PrefabCatalog& catalog,
                                       const worldmodel::MapRules& rules,
                                       const TilesetCache& tilesets,
                                       const MarkerSprites& markerSprites,
                                       const EditorUiConfig& uiConfig):
        catalog_(catalog),
        rules_(rules),
        tilesets_(tilesets),
        markerSprites_(markerSprites),
        uiConfig_(uiConfig),
        previewDrawers_{
                {EditorTool::Place, &ToolPreviewPainter::drawPrefabPreview},
                {EditorTool::Move, &ToolPreviewPainter::drawMovePreview},
                {EditorTool::PlacePortal, &ToolPreviewPainter::drawPlacePortalPreview},
                {EditorTool::PickTarget, &ToolPreviewPainter::drawPickTargetPreview},
        },
        movePreviewDrawers_{
                {EntityKind::Object, &ToolPreviewPainter::drawMoveObjectPreview},
                {EntityKind::Marker, &ToolPreviewPainter::drawMoveMarkerPreview},
                {EntityKind::Portal, &ToolPreviewPainter::drawMovePortalPreview},
        } {}

void ToolPreviewPainter::paintPreview(QPainter* painter, const worldmodel::Map& map,
                                      const CanvasToolState& state, const QRectF& bounds) const {
    const std::optional<worldmodel::TilePos> hover = state.hoverCell();
    const auto it = previewDrawers_.find(state.tool());
    if (!hover.has_value() || !map.contains(*hover) || it == previewDrawers_.end()) {
        return;
    }
    painter->save();
    painter->setClipRect(bounds);
    std::invoke(it->second, this, painter, map, state);
    painter->restore();
}

void ToolPreviewPainter::drawPrefabPreview(QPainter* painter, const worldmodel::Map& map,
                                           const CanvasToolState& state) const {
    const worldmodel::TilePos hoverCell = *state.hoverCell();
    if (const auto marker = state.placingMarker()) {
        drawMarkerPreview(painter, map, hoverCell, *marker);
        return;
    }
    const worldmodel::PrefabDef* prefab = state.activePrefab();
    if (prefab == nullptr) {
        return;
    }
    const int ts = map.tileSize;
    const QPoint origin(hoverCell.column * ts, hoverCell.row * ts);
    const bool valid = map.fits(hoverCell, prefab->width, prefab->height);
    const auto& colors = uiConfig_.colors();
    const QPixmap sprite = tilesets_.prefabPixmap(*prefab);
    drawGhost(painter, sprite, QRect(origin, sprite.size()),
              QRect(origin, QSize(prefab->width * ts, prefab->height * ts)),
              valid ? colors.prefabValid : colors.prefabInvalid, QBrush());
}

void ToolPreviewPainter::drawMarkerPreview(QPainter* painter, const worldmodel::Map& map,
                                           worldmodel::TilePos hoverCell,
                                           worldmodel::MarkerKind kind) const {
    const int ts = map.tileSize;
    const worldmodel::MarkerSpec spec = rules_.markerSpec(kind);
    const worldmodel::TilePos origin = rules_.markerOrigin(kind, hoverCell);
    const QRect rect(origin.column * ts, origin.row * ts, spec.width * ts, spec.height * ts);
    const bool valid = rules_.canPlaceMarker(map, kind, hoverCell);
    const auto& colors = uiConfig_.colors();
    drawGhost(painter, markerSprites_.sprite(kind), rect, rect,
              valid ? colors.markerValid : colors.markerInvalid, QBrush());
}

void ToolPreviewPainter::drawMovePreview(QPainter* painter, const worldmodel::Map& map,
                                         const CanvasToolState& state) const {
    const std::optional<EntityRef> target = state.moveTarget();
    if (!target.has_value()) {
        return;
    }
    const auto it = movePreviewDrawers_.find(target->kind);
    if (it != movePreviewDrawers_.end()) {
        std::invoke(it->second, this, painter, map, state, target->index);
    }
}

void ToolPreviewPainter::drawMoveObjectPreview(QPainter* painter, const worldmodel::Map& map,
                                               const CanvasToolState& state,
                                               std::size_t index) const {
    if (index >= map.objects.size()) {
        return;
    }
    const auto& obj = map.objects[index];
    const int ts = map.tileSize;
    const worldmodel::TilePos hoverCell = *state.hoverCell();
    const QPoint origin(hoverCell.column * ts, hoverCell.row * ts);
    const QPixmap sprite = tilesets_.tilePixmap(obj.tile, obj.width, obj.height);
    drawGhost(painter, sprite, QRect(origin, sprite.size()),
              QRect(origin, QSize(obj.width * ts, obj.height * ts)),
              uiConfig_.colors().moveObjectBorder, QBrush());
}

void ToolPreviewPainter::drawMoveMarkerPreview(QPainter* painter, const worldmodel::Map& map,
                                               const CanvasToolState& state,
                                               std::size_t index) const {
    if (index < map.markers.size()) {
        drawMarkerPreview(painter, map, *state.hoverCell(), map.markers[index].kind);
    }
}

void ToolPreviewPainter::drawMovePortalPreview(QPainter* painter, const worldmodel::Map& map,
                                               const CanvasToolState& state,
                                               std::size_t index) const {
    if (index >= map.portals.size()) {
        return;
    }
    const auto& portal = map.portals[index];
    drawPortalPreviewBox(painter, map.tileSize, *state.hoverCell(), portal.kind, portal.width,
                         portal.height);
}

void ToolPreviewPainter::drawPlacePortalPreview(QPainter* painter, const worldmodel::Map& map,
                                                const CanvasToolState& state) const {
    const PortalPreview& preview = state.portalPreview();
    drawPortalPreviewBox(painter, map.tileSize, *state.hoverCell(), preview.kind, preview.width,
                         preview.height);
}

void ToolPreviewPainter::drawPickTargetPreview(QPainter* painter, const worldmodel::Map& map,
                                               const CanvasToolState& state) const {
    const std::optional<PickTarget>& pick = state.pickTarget();
    if (!pick.has_value()) {
        return;
    }
    const int ts = map.tileSize;
    const worldmodel::TilePos hoverCell = *state.hoverCell();
    const auto& colors = uiConfig_.colors();
    painter->setPen(QPen(colors.pickTargetBorder, 0));
    painter->setBrush(colors.pickTargetFill);
    painter->drawRect(hoverCell.column * ts, hoverCell.row * ts, pick->width * ts,
                      pick->height * ts);
}

void ToolPreviewPainter::drawPortalPreviewBox(QPainter* painter, int ts,
                                              worldmodel::TilePos hoverCell,
                                              worldmodel::PortalKind kind, int width,
                                              int height) const {
    const QPoint origin(hoverCell.column * ts, hoverCell.row * ts);
    const worldmodel::PrefabDef* prefab = catalog_.findByPortalKind(kind);
    // Sin prefab el sprite queda nulo y drawPixmap no pinta nada: solo el recuadro.
    const QPixmap sprite = prefab != nullptr ? tilesets_.prefabPixmap(*prefab) : QPixmap();
    const auto& colors = uiConfig_.colors();
    drawGhost(painter, sprite, QRect(origin, sprite.size()),
              QRect(origin, QSize(width * ts, height * ts)), colors.portalPreviewBorder,
              colors.portalPreviewFill);
}

void ToolPreviewPainter::drawGhost(QPainter* painter, const QPixmap& sprite,
                                   const QRect& spriteTarget, const QRect& frame,
                                   const QColor& border, const QBrush& fill) const {
    painter->setOpacity(uiConfig_.layout().canvas.ghostOpacity);
    painter->drawPixmap(spriteTarget, sprite);
    painter->setOpacity(1.0);
    painter->setPen(QPen(border, 0));
    painter->setBrush(fill);
    painter->drawRect(frame);
}
