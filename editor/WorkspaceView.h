#pragma once

#include <QWidget>
#include <cstddef>

#include "world_model/Marker.h"
#include "world_model/Portal.h"

#include "CanvasToolController.h"
#include "CanvasToolState.h"
#include "EditorUiConfig.h"
#include "ScenarioLabeler.h"

class EditorUiConfig;
class EditorWorldDocument;
class MapCanvasView;
class MapTreeWidget;
class MarkerSprites;
class PaletteView;
class PortalsView;
class QButtonGroup;
class FramedDialog;
class QFrame;
class QLabel;
class QPushButton;
class QTabWidget;
class QToolButton;
class TilesetCache;
class ValidationPanel;

namespace worldmodel {
class PrefabCatalog;
struct PrefabDef;
}  // namespace worldmodel

// Area de edicion: compone barra superior, arbol, lienzo y paletas sobre EditorWorldDocument.
class WorkspaceView: public QWidget {
    Q_OBJECT
public:
    WorkspaceView(EditorWorldDocument& document, const worldmodel::PrefabCatalog& catalog,
                  const TilesetCache& tilesets, const MarkerSprites& markerSprites,
                  const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

signals:
    void backRequested();

private:
    QFrame* buildTopBar();
    QToolButton* makeToolButton(const LabeledIcon& spec, bool checkable, QWidget* parent);
    QPushButton* makePushButton(const LabeledIcon& spec, QWidget* parent);
    void connectSignals();
    void validateNow();
    void saveNow();
    void addExtraMap();
    void removeExtraMap();
    void replaceScenario();
    void onPrefabSelected(const worldmodel::PrefabDef* prefab);
    void onMarkerSelected(worldmodel::MarkerKind kind);
    void onPortalPicked(worldmodel::PortalKind kind, int width, int height);
    void onPortalTargetRequested(std::size_t portalIndex);
    void onWorldReset();
    void onToolChanged(EditorTool tool);
    void syncToolButtons(EditorTool tool);
    // Mientras se elige la celda destino de un portal solo se interactua con el lienzo.
    void setPickTargetUiLocked(bool locked);
    void updateHeading();

    EditorWorldDocument& document_;
    const TilesetCache& tilesets_;
    const EditorUiConfig& uiConfig_;
    CanvasToolState toolState_;
    CanvasToolController toolController_;
    ScenarioLabeler scenarioLabeler_;

    QLabel* heading_ = nullptr;
    QButtonGroup* toolGroup_ = nullptr;
    MapTreeWidget* tree_ = nullptr;
    MapCanvasView* canvas_ = nullptr;
    ValidationPanel* validationPanel_ = nullptr;
    QTabWidget* rightTabs_ = nullptr;
    PaletteView* palette_ = nullptr;
    PortalsView* portals_ = nullptr;
    FramedDialog* validationDialog_ = nullptr;
};
