#pragma once

#include <QMainWindow>
#include <QString>
#include <string>
#include <utility>
#include <vector>

#include "world_model/PrefabCatalog.h"
#include "world_model/ScenarioLibrary.h"
#include "world_model/WorldRepository.h"

#include "EditorWorldDocument.h"
#include "MarkerSprites.h"
#include "TilesetCache.h"

class EditorUiConfig;
class QStackedWidget;
class WelcomeView;
class WorkspaceView;

// Pantalla principal del editor.
class EditorWindow: public QMainWindow {
    Q_OBJECT
public:
    EditorWindow(const EditorUiConfig& uiConfig, const std::string& scenariosDir,
                 const std::string& worldsDir, QWidget* parent = nullptr);

private:
    void loadInitialData(const std::string& scenariosDir);
    void showStartupWarnings();
    void openWorld(const std::string& name);
    void newWorld();

    const EditorUiConfig& uiConfig_;
    worldmodel::ScenarioLibrary scenarios_;
    worldmodel::WorldRepository worlds_;
    worldmodel::PrefabCatalog catalog_;
    TilesetCache tilesets_;
    MarkerSprites markerSprites_;
    EditorWorldDocument document_;
    std::vector<std::pair<QString, QString>> startupWarnings_;
    QStackedWidget* pages_ = nullptr;
    WelcomeView* welcome_ = nullptr;
    WorkspaceView* workspace_ = nullptr;
};
