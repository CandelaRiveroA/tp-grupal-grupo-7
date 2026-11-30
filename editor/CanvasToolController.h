#pragma once

#include <QObject>
#include <Qt>
#include <cstddef>
#include <map>
#include <optional>

#include "world_model/Geometry.h"
#include "world_model/PlacementRejection.h"

#include "CanvasToolState.h"

class EditorWorldDocument;

// Despacha acciones del usuario sobre el lienzo segun la herramienta activa.
class CanvasToolController: public QObject {
    Q_OBJECT

public:
    CanvasToolController(EditorWorldDocument& document, CanvasToolState& toolState,
                         QObject* parent = nullptr);

    void handleLeftClick(worldmodel::TilePos cell);
    bool handleEscape();
    void openPortalAt(worldmodel::TilePos cell);
    Qt::CursorShape cursorShape(bool panning, bool spacePressed) const;

signals:
    void placementRejected(const worldmodel::PlacementRejection& rejection);
    void portalTargetRequested(std::size_t portalIndex);

private:
    using ClickHandler = void (CanvasToolController::*)(worldmodel::TilePos cell);
    using EscapeHandler = bool (CanvasToolController::*)();

    void onPlaceClick(worldmodel::TilePos cell);
    void onEraseClick(worldmodel::TilePos cell);
    void onMoveClick(worldmodel::TilePos cell);
    void onPlacePortalClick(worldmodel::TilePos cell);
    void onPickTargetClick(worldmodel::TilePos cell);

    bool onEscapePickTarget();
    bool onEscapeMove();
    bool onEscapePlacePortal();
    void reportRejection(const std::optional<worldmodel::PlacementRejection>& rejection);

    EditorWorldDocument& document_;
    CanvasToolState& toolState_;
    std::map<EditorTool, ClickHandler> clickHandlers_;
    std::map<EditorTool, EscapeHandler> escapeHandlers_;
    std::map<EditorTool, Qt::CursorShape> toolCursors_;
};
