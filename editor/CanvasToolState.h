#pragma once

#include <QObject>
#include <cstddef>
#include <optional>
#include <string>

#include "world_model/Geometry.h"
#include "world_model/Marker.h"
#include "world_model/Portal.h"

#include "EditorTool.h"
#include "EntityRef.h"

namespace worldmodel {
struct PrefabDef;
}

struct PortalPreview {
    worldmodel::PortalKind kind = worldmodel::PortalKind::Link;
    int width = 1;
    int height = 1;
};

// Portal cuyo destino se esta eligiendo; el recuadro de la celda destino mide width x height.
struct PickTarget {
    std::string originMapId;
    std::size_t portalIndex = 0;
    int width = 1;
    int height = 1;
};

// Fuente unica de verdad para la herramienta activa, seleccion y estado de hover del lienzo.
class CanvasToolState: public QObject {
    Q_OBJECT

public:
    explicit CanvasToolState(QObject* parent = nullptr);

    EditorTool tool() const;
    const worldmodel::PrefabDef* activePrefab() const;
    std::optional<worldmodel::MarkerKind> placingMarker() const;
    std::optional<EntityRef> moveTarget() const;
    const PortalPreview& portalPreview() const;
    // Con valor solo mientras la herramienta es PickTarget.
    const std::optional<PickTarget>& pickTarget() const;
    std::optional<worldmodel::TilePos> hoverCell() const;

    void setTool(EditorTool tool);
    void setActivePrefab(const worldmodel::PrefabDef* prefab);
    void setPlacingMarker(std::optional<worldmodel::MarkerKind> kind);
    void clearPlacement();
    void setMoveTarget(std::optional<EntityRef> target);
    void setActivePortal(worldmodel::PortalKind kind, int width, int height);
    void beginPickTarget(PickTarget target);
    void setHoverCell(std::optional<worldmodel::TilePos> cell);
    void resetAll();

signals:
    void stateChanged();
    void toolChanged(EditorTool tool);

private:
    EditorTool tool_ = EditorTool::Navigate;
    const worldmodel::PrefabDef* activePrefab_ = nullptr;
    std::optional<worldmodel::MarkerKind> placingMarker_;
    std::optional<EntityRef> moveTarget_;
    PortalPreview portalPreview_;
    std::optional<PickTarget> pickTarget_;
    std::optional<worldmodel::TilePos> hoverCell_;
};
