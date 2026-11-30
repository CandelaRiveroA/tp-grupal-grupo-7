#pragma once

#include <QGraphicsView>
#include <QPoint>
#include <optional>

#include "world_model/Geometry.h"

class CanvasToolController;
class CanvasToolState;
class EditorUiConfig;
class EditorWorldDocument;
class MapLayerItem;
class MarkerSprites;
class QEvent;
class QGraphicsScene;
class QKeyEvent;
class QMouseEvent;
class QWheelEvent;
class TilesetCache;

namespace worldmodel {
class PrefabCatalog;
}

// Vista 2D del mapa activo con zoom, paneo y reenvio de entrada al controlador.
class MapCanvasView: public QGraphicsView {
    Q_OBJECT

public:
    MapCanvasView(EditorWorldDocument& document, CanvasToolState& toolState,
                  CanvasToolController& controller, const worldmodel::PrefabCatalog& catalog,
                  const TilesetCache& tilesets, const MarkerSprites& markerSprites,
                  const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

    void setShowCollision(bool show);
    void zoomIn();
    void zoomOut();
    void resetZoom();

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void applyZoom(double targetZoom);
    std::optional<worldmodel::TilePos> cellAt(const QPoint& pos) const;
    void updateCursor();
    void refreshHoveredCell();

    EditorWorldDocument& document_;
    CanvasToolState& toolState_;
    CanvasToolController& controller_;
    QGraphicsScene* scene_ = nullptr;
    MapLayerItem* layerItem_ = nullptr;
    double zoom_ = 1.0;
    bool panning_ = false;
    bool panMoved_ = false;
    bool spacePressed_ = false;
    QPoint panStartPos_;
    QPoint lastPanPos_;
};
