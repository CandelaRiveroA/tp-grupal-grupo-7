#include "MapCanvasView.h"

#include <QApplication>
#include <QCursor>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPixmap>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

#include "world_model/Map.h"

#include "CanvasToolController.h"
#include "CanvasToolState.h"
#include "EditorConstants.h"
#include "EditorUiConfig.h"
#include "EditorWorldDocument.h"
#include "MapLayerItem.h"

MapCanvasView::MapCanvasView(EditorWorldDocument& document, CanvasToolState& toolState,
                             CanvasToolController& controller,
                             const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                             const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig,
                             QWidget* parent):
        QGraphicsView(parent), document_(document), toolState_(toolState), controller_(controller) {
    setRenderHint(QPainter::SmoothPixmapTransform, false);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    updateCursor();

    scene_ = new QGraphicsScene(this);
    setScene(scene_);
    setBackgroundBrush(QPixmap(uiConfig.layout().canvas.background));

    layerItem_ =
            new MapLayerItem(document_, toolState_, catalog, tilesets, markerSprites, uiConfig);
    scene_->addItem(layerItem_);

    connect(&document_, &EditorWorldDocument::activeMapChanged, this, [this] {
        toolState_.setHoverCell(std::nullopt);
        toolState_.setMoveTarget(std::nullopt);
        layerItem_->onMapChanged();
        scene_->setSceneRect(layerItem_->boundingRect());
    });
    connect(&document_, &EditorWorldDocument::activeMapEdited, this,
            [this] { layerItem_->invalidateStaticCache(); });
    connect(&toolState_, &CanvasToolState::stateChanged, this, [this] { layerItem_->update(); });
    connect(&toolState_, &CanvasToolState::toolChanged, this,
            [this](EditorTool) { updateCursor(); });
}

void MapCanvasView::setShowCollision(bool show) { layerItem_->setShowCollision(show); }

void MapCanvasView::zoomIn() { applyZoom(zoom_ * editor::kZoomStep); }

void MapCanvasView::zoomOut() { applyZoom(zoom_ / editor::kZoomStep); }

void MapCanvasView::resetZoom() { applyZoom(1.0); }

void MapCanvasView::wheelEvent(QWheelEvent* event) {
    if (event->angleDelta().y() > 0) {
        zoomIn();
    } else if (event->angleDelta().y() < 0) {
        zoomOut();
    }
    event->accept();
}

void MapCanvasView::mousePressEvent(QMouseEvent* event) {
    const bool panTrigger = event->button() == Qt::MiddleButton ||
                            (event->button() == Qt::LeftButton &&
                             (toolState_.tool() == EditorTool::Navigate || spacePressed_));
    if (panTrigger) {
        panning_ = true;
        panMoved_ = false;
        panStartPos_ = event->pos();
        lastPanPos_ = event->pos();
        updateCursor();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        if (const auto cell = cellAt(event->pos())) {
            controller_.handleLeftClick(*cell);
        }
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);
}

void MapCanvasView::mouseMoveEvent(QMouseEvent* event) {
    if (panning_) {
        if ((event->pos() - panStartPos_).manhattanLength() >= QApplication::startDragDistance()) {
            panMoved_ = true;
        }
        const QPoint delta = event->pos() - lastPanPos_;
        lastPanPos_ = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        event->accept();
        return;
    }
    toolState_.setHoverCell(spacePressed_ ? std::nullopt : cellAt(event->pos()));
    QGraphicsView::mouseMoveEvent(event);
}

void MapCanvasView::mouseReleaseEvent(QMouseEvent* event) {
    if (panning_ && (event->button() == Qt::MiddleButton || event->button() == Qt::LeftButton)) {
        const bool clickInNavigate = event->button() == Qt::LeftButton && !panMoved_ &&
                                     toolState_.tool() == EditorTool::Navigate && !spacePressed_;
        panning_ = false;
        updateCursor();
        if (clickInNavigate) {
            if (const auto cell = cellAt(event->pos())) {
                controller_.openPortalAt(*cell);
            }
        }
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void MapCanvasView::leaveEvent(QEvent* event) {
    toolState_.setHoverCell(std::nullopt);
    QGraphicsView::leaveEvent(event);
}

void MapCanvasView::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && controller_.handleEscape()) {
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        spacePressed_ = true;
        toolState_.setHoverCell(std::nullopt);
        updateCursor();
        event->accept();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

void MapCanvasView::keyReleaseEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        spacePressed_ = false;
        updateCursor();
        refreshHoveredCell();
        event->accept();
        return;
    }
    QGraphicsView::keyReleaseEvent(event);
}

void MapCanvasView::applyZoom(double targetZoom) {
    const double clamped = std::clamp(targetZoom, editor::kMinZoom, editor::kMaxZoom);
    const double factor = clamped / zoom_;
    if (factor != 1.0) {
        scale(factor, factor);
        zoom_ = clamped;
    }
}

std::optional<worldmodel::TilePos> MapCanvasView::cellAt(const QPoint& pos) const {
    const worldmodel::Map* map = document_.activeMap();
    if (map == nullptr || map->tileSize <= 0) {
        return std::nullopt;
    }
    const QPointF scenePos = mapToScene(pos);
    const worldmodel::TilePos cell{
            static_cast<int>(std::floor(scenePos.x() / map->tileSize)),
            static_cast<int>(std::floor(scenePos.y() / map->tileSize)),
    };
    if (!map->contains(cell)) {
        return std::nullopt;
    }
    return cell;
}

void MapCanvasView::updateCursor() {
    viewport()->setCursor(controller_.cursorShape(panning_, spacePressed_));
}

void MapCanvasView::refreshHoveredCell() {
    const QPoint cursorPos = viewport()->mapFromGlobal(QCursor::pos());
    if (!panning_ && viewport()->rect().contains(cursorPos)) {
        toolState_.setHoverCell(cellAt(cursorPos));
    }
}
