#include "CanvasToolState.h"

#include <algorithm>
#include <utility>

CanvasToolState::CanvasToolState(QObject* parent): QObject(parent) {}

EditorTool CanvasToolState::tool() const { return tool_; }

const worldmodel::PrefabDef* CanvasToolState::activePrefab() const { return activePrefab_; }

std::optional<worldmodel::MarkerKind> CanvasToolState::placingMarker() const {
    return placingMarker_;
}

std::optional<EntityRef> CanvasToolState::moveTarget() const { return moveTarget_; }

const PortalPreview& CanvasToolState::portalPreview() const { return portalPreview_; }

const std::optional<PickTarget>& CanvasToolState::pickTarget() const { return pickTarget_; }

std::optional<worldmodel::TilePos> CanvasToolState::hoverCell() const { return hoverCell_; }

void CanvasToolState::setTool(EditorTool nextTool) {
    const bool toolDidChange = (tool_ != nextTool);
    bool changed = toolDidChange;
    if (nextTool != EditorTool::Move && moveTarget_.has_value()) {
        moveTarget_.reset();
        changed = true;
    }
    if (nextTool != EditorTool::PickTarget && pickTarget_.has_value()) {
        pickTarget_.reset();
        changed = true;
    }
    tool_ = nextTool;
    if (toolDidChange) {
        emit toolChanged(tool_);
    }
    if (changed) {
        emit stateChanged();
    }
}

void CanvasToolState::setActivePrefab(const worldmodel::PrefabDef* prefab) {
    const std::optional<worldmodel::MarkerKind> nextMarker =
            prefab != nullptr ? std::nullopt : placingMarker_;
    if (activePrefab_ == prefab && placingMarker_ == nextMarker) {
        return;
    }
    activePrefab_ = prefab;
    placingMarker_ = nextMarker;
    emit stateChanged();
}

void CanvasToolState::setPlacingMarker(std::optional<worldmodel::MarkerKind> kind) {
    const worldmodel::PrefabDef* nextPrefab = kind.has_value() ? nullptr : activePrefab_;
    if (placingMarker_ == kind && activePrefab_ == nextPrefab) {
        return;
    }
    placingMarker_ = kind;
    activePrefab_ = nextPrefab;
    emit stateChanged();
}

void CanvasToolState::clearPlacement() {
    if (activePrefab_ == nullptr && !placingMarker_.has_value()) {
        return;
    }
    activePrefab_ = nullptr;
    placingMarker_.reset();
    emit stateChanged();
}

void CanvasToolState::setMoveTarget(std::optional<EntityRef> target) {
    if (moveTarget_ == target) {
        return;
    }
    moveTarget_ = target;
    emit stateChanged();
}

void CanvasToolState::setActivePortal(worldmodel::PortalKind kind, int width, int height) {
    portalPreview_ = PortalPreview{kind, std::max(1, width), std::max(1, height)};
    setTool(EditorTool::PlacePortal);
}

void CanvasToolState::beginPickTarget(PickTarget target) {
    target.width = std::max(1, target.width);
    target.height = std::max(1, target.height);
    pickTarget_ = std::move(target);
    setTool(EditorTool::PickTarget);
}

void CanvasToolState::setHoverCell(std::optional<worldmodel::TilePos> cell) {
    if (hoverCell_ == cell) {
        return;
    }
    hoverCell_ = cell;
    emit stateChanged();
}

void CanvasToolState::resetAll() {
    activePrefab_ = nullptr;
    placingMarker_.reset();
    moveTarget_.reset();
    hoverCell_.reset();
    portalPreview_ = PortalPreview{};
    pickTarget_.reset();
    if (tool_ != EditorTool::Navigate) {
        tool_ = EditorTool::Navigate;
        emit toolChanged(tool_);
    }
    emit stateChanged();
}
