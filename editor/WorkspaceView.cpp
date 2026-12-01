#include "WorkspaceView.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSize>
#include <QSplitter>
#include <QStringList>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "world_model/PrefabCatalog.h"
#include "world_model/Scenario.h"
#include "world_model/ValidationIssue.h"
#include "world_model/WorldRepository.h"

#include "AddExtraMapDialog.h"
#include "EditorDialog.h"
#include "EditorUiConfig.h"
#include "EditorWorldDocument.h"
#include "FramedDialog.h"
#include "MapCanvasView.h"
#include "MapTreeWidget.h"
#include "MinimapGenerator.h"
#include "PaletteView.h"
#include "PortalsView.h"
#include "TilesetCache.h"
#include "ValidationPanel.h"

WorkspaceView::WorkspaceView(EditorWorldDocument& document,
                             const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                             const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig,
                             QWidget* parent):
        QWidget(parent),
        document_(document),
        tilesets_(tilesets),
        uiConfig_(uiConfig),
        toolState_(this),
        toolController_(document_, toolState_, this),
        scenarioLabeler_(uiConfig) {
    setObjectName("workspaceView");
    setAttribute(Qt::WA_StyledBackground);
    const EditorUiLayout::Workspace& layoutSpec = uiConfig_.layout().workspace;

    tree_ = new MapTreeWidget(document_.rules(), uiConfig_, this);
    canvas_ = new MapCanvasView(document_, toolState_, toolController_, catalog, tilesets_,
                                markerSprites, uiConfig_, this);
    palette_ = new PaletteView(catalog, tilesets_, markerSprites, uiConfig_, this);
    portals_ = new PortalsView(catalog, tilesets_, uiConfig_, this);
    rightTabs_ = new QTabWidget(this);
    rightTabs_->setObjectName("rightTabs");
    rightTabs_->addTab(palette_, uiConfig_.text(UiText::TabPrefabs));
    rightTabs_->addTab(portals_, uiConfig_.text(UiText::TabPortals));

    validationDialog_ = new FramedDialog(uiConfig_.text(UiText::ValidationTitle), uiConfig_, this);
    validationPanel_ =
            new ValidationPanel(layoutSpec.validate.icon, validationDialog_->frameWidget());
    validationDialog_->addWidget(validationPanel_);
    validationDialog_->resize(layoutSpec.validationDialogSize);
    // Modal sin exec(): FramedDialog::exec() fijaria el tamano al sizeHint y pisaria este resize.
    validationDialog_->setModal(true);

    auto* bodySplit = new QSplitter(Qt::Horizontal, this);
    bodySplit->addWidget(tree_);
    bodySplit->addWidget(canvas_);
    bodySplit->addWidget(rightTabs_);
    bodySplit->setStretchFactor(0, 0);
    bodySplit->setStretchFactor(1, 1);
    bodySplit->setStretchFactor(2, 0);
    bodySplit->setSizes(layoutSpec.bodySplitterSizes);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(buildTopBar());
    // Stretch 1: la barra (QFrame, vertical Preferred) no debe repartirse la altura con el cuerpo.
    layout->addWidget(bodySplit, 1);

    connectSignals();
}

QToolButton* WorkspaceView::makeToolButton(const LabeledIcon& spec, bool checkable,
                                           QWidget* parent) {
    auto* btn = new QToolButton(parent);
    btn->setText(spec.label);
    btn->setToolTip(spec.label);
    btn->setIcon(QIcon(spec.icon));
    btn->setCheckable(checkable);
    btn->setObjectName("editorToolButton");
    return btn;
}

QPushButton* WorkspaceView::makePushButton(const LabeledIcon& spec, QWidget* parent) {
    auto* btn = new QPushButton(spec.label, parent);
    btn->setIcon(QIcon(spec.icon));
    btn->setObjectName("editorButton");
    return btn;
}

QFrame* WorkspaceView::buildTopBar() {
    const EditorUiLayout::Workspace& spec = uiConfig_.layout().workspace;
    // Padding, indent e iconSize de la barra salen de editor.qss (QFrame#topBar y sus hijos).
    auto* bar = new QFrame(this);
    bar->setObjectName("topBar");
    heading_ = new QLabel(bar);
    heading_->setObjectName("worldHeading");

    // Orden de creacion = orden de foco con Tab.
    QPushButton* backButton = makePushButton(spec.back, bar);
    QPushButton* validateButton = makePushButton(spec.validate, bar);
    QPushButton* saveButton = makePushButton(spec.save, bar);

    auto* mapsButton = new QToolButton(bar);
    mapsButton->setText(spec.maps.label);
    mapsButton->setCheckable(true);
    mapsButton->setChecked(true);
    mapsButton->setObjectName("editorToolButton");

    toolGroup_ = new QButtonGroup(this);
    toolGroup_->setExclusive(true);
    for (const ToolButtonSpec& tool: spec.tools) {
        toolGroup_->addButton(makeToolButton(tool.button, true, bar), static_cast<int>(tool.tool));
    }
    syncToolButtons(toolState_.tool());

    QToolButton* collisionButton = makeToolButton(spec.collision, true, bar);
    QToolButton* zoomOutButton = makeToolButton(spec.zoomOut, false, bar);
    QToolButton* zoomResetButton = makeToolButton(spec.zoomReset, false, bar);
    QToolButton* zoomInButton = makeToolButton(spec.zoomIn, false, bar);

    auto* top = new QHBoxLayout(bar);
    top->setContentsMargins(0, 0, 0, 0);
    top->addWidget(mapsButton);
    top->addWidget(heading_);
    top->addStretch();
    for (QAbstractButton* button: toolGroup_->buttons()) {
        top->addWidget(button);
    }
    top->addSpacing(spec.topBarSpacing);
    top->addWidget(collisionButton);
    top->addSpacing(spec.topBarSpacing);
    top->addWidget(zoomOutButton);
    top->addWidget(zoomResetButton);
    top->addWidget(zoomInButton);
    top->addSpacing(spec.topBarSpacing);
    top->addWidget(backButton);
    top->addWidget(validateButton);
    top->addWidget(saveButton);

    connect(mapsButton, &QToolButton::toggled, tree_, &QWidget::setVisible);
    connect(toolGroup_, &QButtonGroup::idToggled, this, [this](int id, bool checked) {
        if (checked) {
            toolState_.setTool(static_cast<EditorTool>(id));
        }
    });
    connect(collisionButton, &QToolButton::toggled, canvas_, &MapCanvasView::setShowCollision);
    connect(zoomOutButton, &QToolButton::clicked, canvas_, &MapCanvasView::zoomOut);
    connect(zoomResetButton, &QToolButton::clicked, canvas_, &MapCanvasView::resetZoom);
    connect(zoomInButton, &QToolButton::clicked, canvas_, &MapCanvasView::zoomIn);
    connect(backButton, &QPushButton::clicked, this, [this] {
        if (document_.isDirty() && !EditorDialog(this, uiConfig_)
                                            .confirm(uiConfig_.text(UiText::DiscardChangesTitle),
                                                     uiConfig_.text(UiText::DiscardChangesText))) {
            return;
        }
        emit backRequested();
    });
    connect(validateButton, &QPushButton::clicked, this, &WorkspaceView::validateNow);
    connect(saveButton, &QPushButton::clicked, this, &WorkspaceView::saveNow);
    return bar;
}

void WorkspaceView::connectSignals() {
    connect(tree_, &MapTreeWidget::mapSelected, this,
            [this](const std::string& mapId) { document_.selectMap(mapId); });
    connect(tree_, &MapTreeWidget::addExtraMapRequested, this, &WorkspaceView::addExtraMap);
    connect(tree_, &MapTreeWidget::removeExtraMapRequested, this, &WorkspaceView::removeExtraMap);
    connect(tree_, &MapTreeWidget::changeScenarioRequested, this, &WorkspaceView::replaceScenario);
    connect(validationPanel_, &ValidationPanel::mapSelected, this,
            [this](const std::string& mapId) {
                if (document_.world().maps.contains(mapId)) {
                    document_.selectMap(mapId);
                }
            });
    connect(palette_, &PaletteView::prefabSelected, this, &WorkspaceView::onPrefabSelected);
    connect(palette_, &PaletteView::markerSelected, this, &WorkspaceView::onMarkerSelected);
    connect(palette_, &PaletteView::portalPicked, this, &WorkspaceView::onPortalPicked);
    connect(portals_, &PortalsView::portalPicked, this, &WorkspaceView::onPortalPicked);
    connect(&toolController_, &CanvasToolController::placementRejected, this,
            [this](const worldmodel::PlacementRejection& rejection) {
                const EditorUiConfig::RejectionMessage message =
                        uiConfig_.rejectionMessage(rejection);
                EditorDialog(this, uiConfig_).info(message.title, message.text);
            });
    connect(&toolController_, &CanvasToolController::portalTargetRequested, this,
            &WorkspaceView::onPortalTargetRequested);
    connect(&toolState_, &CanvasToolState::toolChanged, this, &WorkspaceView::onToolChanged);
    connect(&document_, &EditorWorldDocument::worldReset, this, &WorkspaceView::onWorldReset);
    connect(&document_, &EditorWorldDocument::activeMapChanged, this,
            [this] { tree_->selectMap(document_.activeMapId()); });
    connect(&document_, &EditorWorldDocument::mapListChanged, this,
            [this] { tree_->setExtraMaps(document_.world()); });
    connect(&document_, &EditorWorldDocument::dirtyChanged, this,
            [this](bool) { updateHeading(); });
}

void WorkspaceView::onWorldReset() {
    toolState_.resetAll();
    palette_->clearSelection();
    portals_->clearSelection();
    validationPanel_->showIssues({});
    validationDialog_->hide();
    updateHeading();
}

void WorkspaceView::validateNow() {
    validationPanel_->showIssues(document_.validate());
    validationDialog_->show();
    validationDialog_->raise();
}

void WorkspaceView::saveNow() {
    std::vector<worldmodel::ValidationIssue> issues;
    QString savedPath;
    if (!document_.saveIfValid(issues, savedPath)) {
        if (!issues.empty()) {
            validationPanel_->showIssues(issues);
            EditorDialog(this, uiConfig_)
                    .info(uiConfig_.text(UiText::SaveBlockedTitle),
                          uiConfig_.text(UiText::SaveBlockedText,
                                         {QString::number(issues.size())}));
        }
        return;
    }
    validationPanel_->showIssues(issues);
    const std::optional<QStringList> failedMaps =
            MinimapGenerator().generate(document_.world(), tilesets_, document_.repository());
    if (failedMaps.has_value() && failedMaps->isEmpty()) {
        EditorDialog(this, uiConfig_)
                .info(uiConfig_.text(UiText::SavedTitle),
                      uiConfig_.text(UiText::SavedText, {savedPath}));
        return;
    }
    const QString detail = !failedMaps.has_value() ? uiConfig_.text(UiText::MinimapDirFailed) :
                                                     uiConfig_.text(UiText::MinimapMapsFailed,
                                                                    {failedMaps->join(", ")});
    EditorDialog(this, uiConfig_)
            .info(uiConfig_.text(UiText::MinimapFailedTitle),
                  uiConfig_.text(UiText::MinimapFailedText, {savedPath, detail}));
}

void WorkspaceView::addExtraMap() {
    AddExtraMapDialog dialog(document_.scenarios(), document_.world(), document_.rules(),
                             scenarioLabeler_, uiConfig_, this);
    if (dialog.exec() != QDialog::Accepted || dialog.scenario() == nullptr) {
        return;
    }
    document_.addExtraMap(*dialog.scenario(), dialog.mapId());
}

void WorkspaceView::removeExtraMap() {
    if (!EditorDialog(this, uiConfig_)
                 .confirm(uiConfig_.text(UiText::RemoveExtraMapTitle),
                          uiConfig_.text(UiText::RemoveExtraMapText,
                                         {QString::fromStdString(document_.activeMapId())}))) {
        return;
    }
    document_.removeActiveExtraMap();
}

void WorkspaceView::replaceScenario() {
    const QString title = uiConfig_.text(UiText::ReplaceScenarioTitle);
    const std::vector<const worldmodel::Scenario*> options =
            document_.scenarioOptionsForActiveMap();
    if (options.empty()) {
        EditorDialog(this, uiConfig_).info(title, uiConfig_.text(UiText::NoScenarios));
        return;
    }
    QStringList labels;
    for (const worldmodel::Scenario* scenario: options) {
        labels << scenarioLabeler_.label(*scenario);
    }
    const std::optional<QString> chosen =
            EditorDialog(this, uiConfig_)
                    .pickItem(title, uiConfig_.text(UiText::ReplaceScenarioPrompt), labels);
    if (!chosen.has_value()) {
        return;
    }
    const worldmodel::Scenario& scenario = *options[labels.indexOf(*chosen)];
    const bool mandatory = document_.rules().find(document_.activeMapId()) != nullptr;
    const QString confirmMsg = uiConfig_.text(
            UiText::ReplaceScenarioConfirm,
            {QString::fromStdString(document_.activeMapId()), QString::fromStdString(scenario.id),
             mandatory ? uiConfig_.text(UiText::ReplaceScenarioMandatorySuffix) : QString()});
    if (!EditorDialog(this, uiConfig_).confirm(title, confirmMsg)) {
        return;
    }
    document_.replaceActiveScenario(scenario);
}

void WorkspaceView::onPrefabSelected(const worldmodel::PrefabDef* prefab) {
    if (prefab == nullptr) {
        toolState_.clearPlacement();
        return;
    }
    toolState_.setActivePrefab(prefab);
    toolState_.setTool(EditorTool::Place);
}

void WorkspaceView::onMarkerSelected(worldmodel::MarkerKind kind) {
    toolState_.setPlacingMarker(kind);
    toolState_.setTool(EditorTool::Place);
}

void WorkspaceView::onPortalPicked(worldmodel::PortalKind kind, int width, int height) {
    toolState_.setActivePortal(kind, width, height);
}

void WorkspaceView::onPortalTargetRequested(std::size_t portalIndex) {
    const worldmodel::Map* activeMap = document_.activeMap();
    if (activeMap == nullptr || portalIndex >= activeMap->portals.size()) {
        return;
    }
    const auto& portal = activeMap->portals[portalIndex];
    std::optional<std::string> targetMap;
    if (portal.kind == worldmodel::PortalKind::Link) {
        QStringList mapIds;
        for (const std::string& id: std::views::keys(document_.world().maps)) {
            mapIds << QString::fromStdString(id);
        }
        const std::optional<QString> chosen =
                EditorDialog(this, uiConfig_)
                        .pickItem(uiConfig_.text(UiText::LinkPortalTitle),
                                  uiConfig_.text(UiText::LinkPortalPrompt), mapIds);
        if (!chosen.has_value() || chosen->isEmpty()) {
            return;
        }
        targetMap = chosen->toStdString();
    } else {
        targetMap = document_.rules().expectedPortalTarget(activeMap->id, portal.kind);
    }
    if (!targetMap.has_value() || !document_.world().maps.contains(*targetMap)) {
        return;
    }
    PickTarget pick{activeMap->id, portalIndex, portal.width, portal.height};
    document_.selectMap(*targetMap);
    toolState_.beginPickTarget(std::move(pick));
}

void WorkspaceView::onToolChanged(EditorTool tool) {
    syncToolButtons(tool);
    setPickTargetUiLocked(tool == EditorTool::PickTarget);
}

void WorkspaceView::syncToolButtons(EditorTool tool) {
    if (QAbstractButton* btn = toolGroup_->button(static_cast<int>(tool))) {
        btn->setChecked(true);
        return;
    }
    toolGroup_->setExclusive(false);
    for (QAbstractButton* button: toolGroup_->buttons()) {
        button->setChecked(false);
    }
    toolGroup_->setExclusive(true);
}

void WorkspaceView::setPickTargetUiLocked(bool locked) {
    tree_->setEnabled(!locked);
    rightTabs_->setEnabled(!locked);
    for (QAbstractButton* button: toolGroup_->buttons()) {
        button->setEnabled(!locked);
    }
    if (locked) {
        heading_->setText(uiConfig_.text(UiText::PickTargetHeading));
    } else {
        updateHeading();
    }
}

void WorkspaceView::updateHeading() {
    heading_->setText(
            QString::fromStdString(document_.world().name + (document_.isDirty() ? " *" : "")));
}
