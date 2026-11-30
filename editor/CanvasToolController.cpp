#include "CanvasToolController.h"

#include <functional>
#include <optional>

#include "world_model/Geometry.h"
#include "world_model/Portal.h"

#include "EditorWorldDocument.h"

CanvasToolController::CanvasToolController(EditorWorldDocument& document,
                                           CanvasToolState& toolState, QObject* parent):
        QObject(parent),
        document_(document),
        toolState_(toolState),
        clickHandlers_{
                {EditorTool::Place, &CanvasToolController::onPlaceClick},
                {EditorTool::Erase, &CanvasToolController::onEraseClick},
                {EditorTool::Move, &CanvasToolController::onMoveClick},
                {EditorTool::PlacePortal, &CanvasToolController::onPlacePortalClick},
                {EditorTool::PickTarget, &CanvasToolController::onPickTargetClick},
        },
        escapeHandlers_{
                {EditorTool::PickTarget, &CanvasToolController::onEscapePickTarget},
                {EditorTool::Move, &CanvasToolController::onEscapeMove},
                {EditorTool::PlacePortal, &CanvasToolController::onEscapePlacePortal},
        },
        toolCursors_{
                {EditorTool::Navigate, Qt::OpenHandCursor},
        } {}

void CanvasToolController::handleLeftClick(worldmodel::TilePos cell) {
    const auto it = clickHandlers_.find(toolState_.tool());
    if (it != clickHandlers_.end()) {
        std::invoke(it->second, this, cell);
    }
}

bool CanvasToolController::handleEscape() {
    const auto it = escapeHandlers_.find(toolState_.tool());
    if (it == escapeHandlers_.end()) {
        return false;
    }
    return std::invoke(it->second, this);
}

void CanvasToolController::openPortalAt(worldmodel::TilePos cell) {
    if (const std::optional<std::size_t> index = document_.portalAt(cell)) {
        emit portalTargetRequested(*index);
    }
}

Qt::CursorShape CanvasToolController::cursorShape(bool panning, bool spacePressed) const {
    if (panning) {
        return Qt::ClosedHandCursor;
    }
    if (spacePressed) {
        return Qt::OpenHandCursor;
    }
    const auto it = toolCursors_.find(toolState_.tool());
    return it != toolCursors_.end() ? it->second : Qt::CrossCursor;
}

void CanvasToolController::onPlaceClick(worldmodel::TilePos cell) {
    if (const auto marker = toolState_.placingMarker()) {
        reportRejection(document_.placeMarker(*marker, cell));
        return;
    }
    if (const worldmodel::PrefabDef* prefab = toolState_.activePrefab()) {
        reportRejection(document_.placePrefab(*prefab, cell));
    }
}

void CanvasToolController::onEraseClick(worldmodel::TilePos cell) { document_.eraseAt(cell); }

void CanvasToolController::onMoveClick(worldmodel::TilePos cell) {
    const std::optional<EntityRef> current = toolState_.moveTarget();
    if (!current.has_value()) {
        toolState_.setMoveTarget(document_.hitTestAt(cell));
        return;
    }
    reportRejection(document_.moveEntity(*current, cell));
    toolState_.setMoveTarget(std::nullopt);
}

void CanvasToolController::onPlacePortalClick(worldmodel::TilePos cell) {
    const PortalPreview& preview = toolState_.portalPreview();
    const std::optional<std::size_t> index =
            document_.placePortal(preview.kind, cell, preview.width, preview.height);
    if (!index.has_value()) {
        // placePortal solo falla si el portal no entra en el mapa activo.
        emit placementRejected({worldmodel::RejectionKind::PortalOutsideMap, std::nullopt, {}});
        return;
    }
    toolState_.setTool(EditorTool::Navigate);
    emit portalTargetRequested(*index);
}

void CanvasToolController::onPickTargetClick(worldmodel::TilePos cell) {
    // Copia: volver a Navigate descarta el PickTarget del estado.
    const std::optional<PickTarget> pick = toolState_.pickTarget();
    if (!pick.has_value()) {
        return;
    }
    document_.setPortalTarget(pick->originMapId, pick->portalIndex, document_.activeMapId(), cell);
    document_.selectMap(pick->originMapId);
    toolState_.setTool(EditorTool::Navigate);
}

bool CanvasToolController::onEscapePickTarget() {
    if (const std::optional<PickTarget> pick = toolState_.pickTarget()) {
        document_.selectMap(pick->originMapId);
    }
    toolState_.setTool(EditorTool::Navigate);
    return true;
}

bool CanvasToolController::onEscapeMove() {
    if (toolState_.moveTarget().has_value()) {
        toolState_.setMoveTarget(std::nullopt);
        return true;
    }
    toolState_.setTool(EditorTool::Navigate);
    return true;
}

bool CanvasToolController::onEscapePlacePortal() {
    toolState_.setTool(EditorTool::Navigate);
    return true;
}

void CanvasToolController::reportRejection(
        const std::optional<worldmodel::PlacementRejection>& rejection) {
    if (rejection.has_value()) {
        emit placementRejected(*rejection);
    }
}
