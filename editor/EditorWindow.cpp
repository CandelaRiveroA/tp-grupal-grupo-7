#include "EditorWindow.h"

#include <QIcon>
#include <QStackedWidget>
#include <QTimer>
#include <exception>
#include <filesystem>
#include <string>

#include "qt_theme/GameCursor.h"
#include "world_model/PrefabCatalogLoader.h"
#include "world_model/ScenarioLibraryLoader.h"

#include "EditorConstants.h"
#include "EditorDialog.h"
#include "EditorUiConfig.h"
#include "NewWorldDialog.h"
#include "WelcomeView.h"
#include "WorkspaceView.h"

EditorWindow::EditorWindow(const EditorUiConfig& uiConfig, const std::string& scenariosDir,
                           const std::string& worldsDir, QWidget* parent):
        QMainWindow(parent),
        uiConfig_(uiConfig),
        worlds_(worldsDir),
        tilesets_(editor::kAssetsDir),
        markerSprites_(uiConfig_),
        document_(scenarios_, worlds_, catalog_, this) {
    loadInitialData(scenariosDir);

    const EditorUiLayout::Window& windowSpec = uiConfig_.layout().window;
    setWindowTitle(windowSpec.title);
    setCursor(GameCursor().cursor());
    setWindowIcon(QIcon(windowSpec.icon));

    pages_ = new QStackedWidget(this);
    setCentralWidget(pages_);
    welcome_ = new WelcomeView(worlds_, uiConfig_, this);
    // Las hojas del catalogo ya se cargaron al inicio; el canvas repinta por
    // activeMapChanged/Edited.
    connect(&document_, &EditorWorldDocument::worldTilesetsChanged, this,
            [this] { tilesets_.loadTilesets(document_.world().tilesets); });
    workspace_ = new WorkspaceView(document_, catalog_, tilesets_, markerSprites_, uiConfig_, this);
    pages_->addWidget(welcome_);
    pages_->addWidget(workspace_);

    connect(welcome_, &WelcomeView::openWorldRequested, this, &EditorWindow::openWorld);
    connect(welcome_, &WelcomeView::newWorldRequested, this, &EditorWindow::newWorld);
    connect(workspace_, &WorkspaceView::backRequested, this, [this] {
        pages_->setCurrentWidget(welcome_);
        welcome_->refresh();
    });
    connect(&document_, &EditorWorldDocument::errorOccurred, this,
            [this](DocumentOperation operation, const QString& detail) {
                EditorDialog(this, uiConfig_)
                        .info(uiConfig_.operationErrorTitle(operation), detail);
            });

    welcome_->refresh();
    if (!startupWarnings_.empty()) {
        QTimer::singleShot(0, this, &EditorWindow::showStartupWarnings);
    }
}

void EditorWindow::loadInitialData(const std::string& scenariosDir) {
    if (std::filesystem::is_directory(scenariosDir)) {
        try {
            scenarios_ = worldmodel::ScenarioLibraryLoader().loadFromDirectory(scenariosDir);
        } catch (const std::exception& error) {
            startupWarnings_.emplace_back("Error al cargar escenarios",
                                          QString::fromStdString(error.what()));
        }
    }
    try {
        catalog_ = worldmodel::PrefabCatalogLoader().loadFromFile(editor::kPrefabsTomlPath);
    } catch (const std::exception& error) {
        startupWarnings_.emplace_back("No se pudo cargar prefabs",
                                      QString::fromStdString(error.what()));
    }
    tilesets_.loadTilesets(catalog_.tilesets());
}

void EditorWindow::showStartupWarnings() {
    for (const auto& [title, detail]: startupWarnings_) {
        EditorDialog(this, uiConfig_).info(title, detail);
    }
    startupWarnings_.clear();
}

void EditorWindow::openWorld(const std::string& name) {
    if (document_.openWorld(name)) {
        pages_->setCurrentWidget(workspace_);
    }
}

void EditorWindow::newWorld() {
    NewWorldDialog dialog(worlds_, document_.rules(), uiConfig_, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    if (document_.createDefaultWorld(dialog.worldName())) {
        pages_->setCurrentWidget(workspace_);
    }
}
