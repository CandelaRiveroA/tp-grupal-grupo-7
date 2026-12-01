#include "JoinCodeScreen.h"

#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>
#include <utility>

#include "qt/services/SaveService.h"
#include "qt/services/SessionService.h"
#include "qt/theme/JoinCodeRects.h"
#include "qt/theme/LobbyConstants.h"
#include "qt/util/SavedCharacterFinder.h"
#include "qt/widgets/PromptForm.h"
#include "qt_theme/TitleButton.h"

JoinCodeScreen::JoinCodeScreen(const LobbyAssets& assets, SaveService* saves,
                               SessionService* sessions, QWidget* parent):
        Screen(parent),
        saveService_(saves),
        sessionService_(sessions),
        searchStatus_("Buscando personaje..."),
        joinStatus_("Uniéndose..."),
        searchFallbackError_("No se pudo buscar tu personaje."),
        joinFallbackError_("No se pudo unir a la partida.") {
    setObjectName("joinCode");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(JoinCodeRects::kMarginLeft, JoinCodeRects::kMarginTop,
                               LobbyConstants::kScreenMarginRight,
                               LobbyConstants::kScreenMarginBottom);

    auto* central = new QWidget(this);
    auto* centralLayout = new QVBoxLayout(central);

    centralLayout->setSpacing(0);
    centralLayout->setContentsMargins(0, 0, JoinCodeRects::kCentralRightMargin, 0);
    layout->addWidget(central);

    centralLayout->addSpacing(JoinCodeRects::kScrollTopY - JoinCodeRects::kMarginTop);

    form_ = new PromptForm(assets, "Ingresá el código de invitación...", central);
    centralLayout->addWidget(form_);

    centralLayout->addSpacing(JoinCodeRects::kStatusGap);
    status_ = addStatusLabel(centralLayout);

    layout->addStretch();

    backButton_ = addBackButton(layout, assets);

    states_.bind(ScreenState::Loading, status_);
    states_.bind(ScreenState::Error, status_);

    connect(form_, &PromptForm::submitted, this, &JoinCodeScreen::onCodeSubmitted);
    connect(saveService_, &SaveService::savesReady, this, &JoinCodeScreen::onSavesReady);
    connect(saveService_, &SaveService::savesFailed, this, &JoinCodeScreen::onSavesFailed);
    connect(sessionService_, &SessionService::gameJoined, this, &JoinCodeScreen::onGameJoined);
    connect(sessionService_, &SessionService::sessionFailed, this,
            &JoinCodeScreen::onSessionFailed);
}

void JoinCodeScreen::onEnter() {
    resetState();
    form_->focusInput();
    Screen::onEnter();
}

void JoinCodeScreen::onExit() {
    saveService_->cancelPending();
    resetState();
    Screen::onExit();
}

void JoinCodeScreen::onCodeSubmitted(std::string code) {
    if (pending_ != Pending::None) {
        return;
    }
    code_ = std::move(code);
    savedPlayer_.reset();
    pending_ = Pending::Searching;
    setBusy(true);
    showState(ScreenState::Loading, searchStatus_);
    // el servidor solo guarda al cambiar de día; si salió antes, pasa por
    //  CharacterScreen.
    saveService_->requestSaves(username());
}

void JoinCodeScreen::onSavesReady(std::vector<SaveSummary> saves) {
    if (pending_ != Pending::Searching) {
        return;
    }
    savedPlayer_ = SavedCharacterFinder().find(saves, code_);
    if (!savedPlayer_.has_value()) {
        const std::string code = code_;
        resetState();
        emit joinAccepted(code);
        return;
    }

    pending_ = Pending::Joining;
    showState(ScreenState::Loading, joinStatus_);
    sessionService_->joinGame(code_, username(), savedPlayer_->name, savedPlayer_->appearance);
}

void JoinCodeScreen::onSavesFailed(ServiceError error) {
    if (pending_ != Pending::Searching) {
        return;
    }
    pending_ = Pending::None;
    setBusy(false);
    showState(ScreenState::Error, errorMessages_.textFor(error, searchFallbackError_));
    form_->focusInput();
}

void JoinCodeScreen::onGameJoined(const std::string& gameName, const std::string& worldName) {
    if (pending_ != Pending::Joining || !savedPlayer_.has_value()) {
        return;
    }
    CharacterSelection selection{savedPlayer_->name, gameName, worldName, savedPlayer_->appearance};
    resetState();
    emit characterConfirmed(std::move(selection));
}

void JoinCodeScreen::onSessionFailed(ServiceError error) {
    if (pending_ != Pending::Joining) {
        return;
    }
    pending_ = Pending::None;
    savedPlayer_.reset();
    setBusy(false);
    showState(ScreenState::Error, errorMessages_.textFor(error, joinFallbackError_));
    form_->focusInput();
}

void JoinCodeScreen::showState(ScreenState state, const QString& message) {
    status_->setText(message);
    states_.setState(state);
}

void JoinCodeScreen::setBusy(bool busy) {
    form_->setEnabled(!busy);
    backButton_->setEnabled(!busy);
}

void JoinCodeScreen::resetState() {
    pending_ = Pending::None;
    code_.clear();
    savedPlayer_.reset();
    setBusy(false);
    showState(ScreenState::Ready, QString());
}

void JoinCodeScreen::paintEvent(QPaintEvent* event) {
    Screen::paintEvent(event);
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, JoinCodeRects::kBackdropDimAlpha));
}
