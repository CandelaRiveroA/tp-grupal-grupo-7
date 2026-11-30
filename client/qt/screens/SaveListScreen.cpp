#include "SaveListScreen.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

#include "qt/services/SaveService.h"
#include "qt/services/SessionService.h"
#include "qt/theme/LobbyAssets.h"
#include "qt/theme/LobbyConstants.h"
#include "qt/theme/SaveListRects.h"
#include "qt/widgets/SaveRowButton.h"
#include "qt_theme/TitleButton.h"

SaveListScreen::SaveListScreen(const LobbyAssets& assets, SaveService* saves,
                               SessionService* sessions, const CharacterLayerSource& source,
                               QWidget* parent):
        Screen(parent),
        assets_(assets),
        saveService_(saves),
        sessionService_(sessions),
        source_(source) {
    setObjectName("saveList");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(LobbyConstants::kScreenMarginLeft, LobbyConstants::kScreenMarginTop,
                               LobbyConstants::kScreenMarginRight,
                               LobbyConstants::kScreenMarginBottom);
    layout->setSpacing(0);

    layout->addStretch(SaveListRects::kStretchTop);

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch(SaveListRects::kStretchLeft);

    window_ = new QLabel(this);
    window_->setObjectName("saveWindow");
    window_->setPixmap(assets_.saveList().windowBox);
    window_->setFixedSize(SaveListRects::kWindowW, SaveListRects::kWindowH);
    centerRow->addWidget(window_);

    auto* windowLayout = new QVBoxLayout(window_);
    windowLayout->setContentsMargins(SaveListRects::kWindowPad, SaveListRects::kWindowPad,
                                     SaveListRects::kWindowPad, SaveListRects::kWindowPad);

    scroll_ = new QScrollArea(window_);
    scroll_->setObjectName("saveScroll");
    scroll_->setWidgetResizable(true);
    scroll_->setFrameShape(QFrame::NoFrame);
    scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll_->setAutoFillBackground(false);
    scroll_->viewport()->setAutoFillBackground(false);
    scroll_->setVisible(false);
    windowLayout->addWidget(scroll_, 1);

    rowsHost_ = new QWidget(scroll_);
    rowsHost_->setObjectName("saveRowsHost");
    // lo apagamos para que la zona libre muestre el panel y no el Window gris.
    rowsHost_->setAutoFillBackground(false);
    rowsLayout_ = new QVBoxLayout(rowsHost_);
    rowsLayout_->setContentsMargins(0, 0, 0, 0);
    rowsLayout_->setSpacing(0);
    rowsLayout_->setAlignment(Qt::AlignTop);
    scroll_->setWidget(rowsHost_);

    group_ = new QButtonGroup(this);
    connect(group_, &QButtonGroup::idClicked, this, &SaveListScreen::onRowClicked);

    status_ = addStatusLabel(windowLayout);

    retry_ = new QPushButton("Reintentar", window_);
    retry_->setObjectName("retryButton");
    retry_->setVisible(false);
    connect(retry_, &QPushButton::clicked, this, &SaveListScreen::requestSaves);
    windowLayout->addWidget(retry_, 0, Qt::AlignHCenter);

    centerRow->addSpacing(SaveListRects::kArrowsGap);

    auto* arrows = new QVBoxLayout();
    scrollUp_ = new TitleButton(assets_.saveList().upArrow, assets_.saveList().upArrowHover,
                                "Subir", this);
    scrollUp_->setObjectName("scrollUpButton");
    scrollUp_->setFixedSize(SaveListRects::kScrollArrowW, SaveListRects::kScrollArrowH);
    scrollDown_ = new TitleButton(assets_.saveList().downArrow, assets_.saveList().downArrowHover,
                                  "Bajar", this);
    scrollDown_->setObjectName("scrollDownButton");
    scrollDown_->setFixedSize(SaveListRects::kScrollArrowW, SaveListRects::kScrollArrowH);
    connect(scrollUp_, &QAbstractButton::clicked, this, [this]() { scrollBy(-1); });
    connect(scrollDown_, &QAbstractButton::clicked, this, [this]() { scrollBy(1); });

    arrows->addSpacing(SaveListRects::kScrollArrowGapTop);
    arrows->addWidget(scrollUp_);
    arrows->addStretch(1);
    arrows->addWidget(scrollDown_);
    arrows->addSpacing(SaveListRects::kScrollArrowGapBottom);
    centerRow->addLayout(arrows);
    centerRow->addStretch(SaveListRects::kStretchRight);

    layout->addLayout(centerRow);
    layout->addStretch(SaveListRects::kStretchBottom);

    backButton_ = addBackButton(layout, assets_);

    connect(saveService_, &SaveService::savesReady, this, &SaveListScreen::showSaves);
    connect(saveService_, &SaveService::savesFailed, this, &SaveListScreen::showError);
    connect(saveService_, &SaveService::saveDeleted, this, &SaveListScreen::onSaveDeleted);
    connect(saveService_, &SaveService::deleteFailed, this, &SaveListScreen::onDeleteFailed);
    connect(sessionService_, &SessionService::gameLoaded, this, &SaveListScreen::onGameLoaded);
    connect(sessionService_, &SessionService::sessionFailed, this,
            &SaveListScreen::onSessionFailed);

    states_.bind(ScreenState::Ready, scroll_);
    states_.bind(ScreenState::Loading, status_);
    states_.bind(ScreenState::Empty, status_);
    states_.bind(ScreenState::Error, status_);
    states_.bind(ScreenState::Error, retry_);

    connect(scroll_->verticalScrollBar(), &QScrollBar::valueChanged, this,
            &SaveListScreen::updateNavigation);
    connect(scroll_->verticalScrollBar(), &QScrollBar::rangeChanged, this,
            &SaveListScreen::updateNavigation);
    updateNavigation();
}

void SaveListScreen::onEnter() {
    // Siempre se vuelve a pedir: el server puede haber creado o borrado
    // partidas desde la última visita.
    Screen::onEnter();
    requestSaves();
}

void SaveListScreen::onExit() {
    saveService_->cancelPending();
    pending_ = Pending::None;
    selectedSave_.reset();
    Screen::onExit();
    updateNavigation();
}

void SaveListScreen::requestSaves() {
    if (pending_ != Pending::None) {
        return;
    }
    pending_ = Pending::Loading;
    showState(ScreenState::Loading, "Buscando partidas...");
    saveService_->requestSaves(username());
}

void SaveListScreen::showSaves(std::vector<SaveSummary> saves) {
    if (pending_ != Pending::Loading) {
        return;
    }
    pending_ = Pending::None;
    saves_ = std::move(saves);
    renderRows();
}

void SaveListScreen::renderRows() {
    selectedSave_.reset();
    clearRows();

    const int count = static_cast<int>(saves_.size());
    for (int i = 0; i < count; ++i) {
        rowsLayout_->addWidget(makeRow(saves_[i], i));
    }

    if (saves_.empty()) {
        showState(ScreenState::Empty, "No hay partidas guardadas.");
        return;
    }
    showState(ScreenState::Ready, QString());
}

void SaveListScreen::showError(ServiceError error) {
    if (pending_ != Pending::Loading) {
        return;
    }
    pending_ = Pending::None;
    showState(ScreenState::Error,
              errorMessages_.textFor(error, "No se pudieron abrir las partidas."));
}

void SaveListScreen::showState(ScreenState state, const QString& message) {
    if (state != ScreenState::Ready) {
        status_->setText(message);
    }
    states_.setState(state);
    updateNavigation();
}

void SaveListScreen::updateNavigation() {
    const bool busy = pending_ != Pending::None;
    const bool scrollable = static_cast<int>(saves_.size()) > SaveListRects::kVisibleRows;
    QScrollBar* bar = scroll_->verticalScrollBar();

    // Ocupado: las filas se ven deshabilitadas y no se puede navegar.
    scroll_->setEnabled(!busy);
    backButton_->setEnabled(!busy);
    scrollUp_->setEnabled(!busy && scrollable && bar->value() > bar->minimum());
    scrollDown_->setEnabled(!busy && scrollable && bar->value() < bar->maximum());
}

void SaveListScreen::scrollBy(int rows) {
    QScrollBar* bar = scroll_->verticalScrollBar();
    bar->setValue(bar->value() + rows * SaveListRects::kRowH);
}

void SaveListScreen::clearRows() {
    while (QLayoutItem* item = rowsLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

QWidget* SaveListScreen::makeRow(const SaveSummary& save, int index) {
    auto* row = new SaveRowButton(save, index + 1, source_, assets_, rowsHost_);
    // El servidor todavía no borra guardados: sin botón en lugar de uno que siempre falla.
    if (!saveService_->canDelete()) {
        row->findChild<QAbstractButton*>("deleteSaveButton")->hide();
    }
    group_->addButton(row, index);
    connect(row, &SaveRowButton::deleteRequested, this,
            [this, saveId = save.id]() { onDeleteClicked(saveId); });
    return row;
}

void SaveListScreen::onRowClicked(int index) {
    if (pending_ != Pending::None || index < 0 || index >= static_cast<int>(saves_.size())) {
        return;
    }
    selectedSave_ = index;
    pending_ = Pending::Selecting;
    showState(ScreenState::Loading, "Cargando partida...");
    sessionService_->loadGame(saves_[index], username());
}

void SaveListScreen::onGameLoaded() {
    if (pending_ != Pending::Selecting) {
        return;
    }
    pending_ = Pending::None;
    emit saveLoaded(saves_[*selectedSave_]);
}

void SaveListScreen::onSessionFailed(ServiceError error) {
    if (pending_ != Pending::Selecting) {
        return;
    }
    pending_ = Pending::None;
    selectedSave_.reset();
    showState(ScreenState::Error, errorMessages_.textFor(error, "No se pudo cargar la partida."));
}

void SaveListScreen::onDeleteClicked(std::uint32_t saveId) {
    if (pending_ != Pending::None) {
        return;
    }
    const auto it = std::find_if(saves_.begin(), saves_.end(),
                                 [saveId](const SaveSummary& save) { return save.id == saveId; });
    if (it == saves_.end()) {
        return;
    }
    pending_ = Pending::Deleting;
    showState(ScreenState::Loading, "Eliminando partida...");
    saveService_->deleteSave(saveId);
}

void SaveListScreen::onSaveDeleted(std::uint32_t saveId) {
    if (pending_ != Pending::Deleting) {
        return;  // respuesta tardía tras onExit()
    }
    pending_ = Pending::None;
    std::erase_if(saves_, [saveId](const SaveSummary& save) { return save.id == saveId; });
    renderRows();
}

void SaveListScreen::onDeleteFailed(ServiceError error) {
    if (pending_ != Pending::Deleting) {
        return;
    }
    pending_ = Pending::None;
    showState(ScreenState::Error, errorMessages_.textFor(error, "No se pudo eliminar la partida."));
}
