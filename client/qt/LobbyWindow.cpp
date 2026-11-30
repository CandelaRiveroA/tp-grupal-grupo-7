#include "LobbyWindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <string>
#include <utility>
#include <vector>

#include "core/MusicControl.h"
#include "core/WindowConfig.h"
#include "qt/screens/CharacterScreen.h"
#include "qt/screens/CharacterSelection.h"
#include "qt/screens/JoinCodeScreen.h"
#include "qt/screens/MainMenuScreen.h"
#include "qt/screens/SaveListScreen.h"
#include "qt/screens/UsernameScreen.h"
#include "qt/services/CharacterSpriteComposer.h"
#include "qt/services/NetworkSaveService.h"
#include "qt/services/NetworkSessionService.h"
#include "qt/services/NetworkWorldService.h"
#include "qt_theme/GameCursor.h"
#include "qt_theme/TitleSpriteRects.h"

LobbyWindow::LobbyWindow(const core::WindowConfig& config,
                         const world::CharacterCatalog& characters,
                         const world::CharacterPalettes& palettes, core::MusicControl* music,
                         QWidget* parent):
        QWidget(parent),
        music_(music),
        screenMusic_({{ScreenId::Username, core::MusicTrack::MenuTheme},
                      {ScreenId::MainMenu, core::MusicTrack::MenuTheme},
                      {ScreenId::SaveList, core::MusicTrack::MenuTheme},
                      {ScreenId::JoinCode, core::MusicTrack::MenuTheme},
                      {ScreenId::Character, core::MusicTrack::CharacterSelect}}) {
    setWindowTitle(QString::fromStdString(config.title()));
    setFixedSize(TITLE_SCREEN_W, TITLE_SCREEN_H);
    setCursor(GameCursor().cursor());

    stack_ = new QStackedWidget(this);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(stack_);

    auto* username = new UsernameScreen(assets_, stack_);
    registerScreen(ScreenId::Username, username);
    connect(username, &UsernameScreen::usernameConfirmed, this, &LobbyWindow::onUsernameConfirmed);

    auto* menu = new MainMenuScreen(assets_, stack_);
    registerScreen(ScreenId::MainMenu, menu);
    connect(menu, &MainMenuScreen::exitRequested, this, &QWidget::close);
    connect(menu, &MainMenuScreen::newGameRequested, this, &LobbyWindow::onNewGameRequested);

    worldService_ = new NetworkWorldService(this);
    connect(worldService_, &NetworkWorldService::worldsReady, this, &LobbyWindow::onWorldsReady);
    connect(worldService_, &NetworkWorldService::worldsFailed, this, &LobbyWindow::onWorldsFailed);

    sessions_ = new NetworkSessionService(this);
    auto* composer = new CharacterSpriteComposer(characters, palettes, this);

    auto* joinSaveService = new NetworkSaveService(this);
    auto* joins = new JoinCodeScreen(assets_, joinSaveService, sessions_, stack_);
    registerScreen(ScreenId::JoinCode, joins);
    connect(joins, &JoinCodeScreen::joinAccepted, this, &LobbyWindow::onJoinAccepted);
    connect(joins, &JoinCodeScreen::characterConfirmed, this, &LobbyWindow::onCharacterConfirmed);

    auto* saveService = new NetworkSaveService(this);
    auto* saves = new SaveListScreen(assets_, saveService, sessions_, *composer, stack_);
    registerScreen(ScreenId::SaveList, saves);
    connect(saves, &SaveListScreen::saveLoaded, this, &LobbyWindow::onSaveLoaded);

    character_ = new CharacterScreen(assets_, sessions_, *composer, stack_);
    registerScreen(ScreenId::Character, character_);
    connect(character_, &CharacterScreen::characterConfirmed, this,
            &LobbyWindow::onCharacterConfirmed);

    current_ = username;
    stack_->setCurrentWidget(username);
    username->onEnter();
    playMusicFor(ScreenId::Username);
}

std::optional<core::SessionConfig> LobbyWindow::result() { return std::move(selection_); }

void LobbyWindow::playMusicFor(ScreenId id) {
    if (music_ == nullptr) {
        return;
    }
    const auto track = screenMusic_.find(id);
    if (track != screenMusic_.end()) {
        music_->play(track->second);
    }
}

void LobbyWindow::registerScreen(ScreenId id, Screen* screen) {
    screens_[id] = screen;
    stack_->addWidget(screen);
    connect(screen, &Screen::requestNavigate, this, &LobbyWindow::navigateTo);
    connect(screen, &Screen::backRequested, this, &LobbyWindow::goBack);
}

void LobbyWindow::navigateTo(ScreenId id) {
    auto it = screens_.find(id);
    if (it == screens_.end() || it->second == current_) {
        return;
    }

    current_->onExit();
    current_ = it->second;
    current_->setUsername(username_);
    stack_->setCurrentWidget(current_);
    current_->onEnter();
    playMusicFor(id);
}

void LobbyWindow::goBack() {
    sessions_->discardConnection();
    worldService_->cancel();
    worldRequestPending_ = false;
    navigateTo(current_->backTarget());
}

void LobbyWindow::onUsernameConfirmed(std::string username) {
    username_ = std::move(username);
    navigateTo(ScreenId::MainMenu);
}

void LobbyWindow::acceptSelection(core::SessionConfig session) {
    session.connection = sessions_->takeConnection();
    selection_ = std::move(session);
    close();
    QApplication::quit();
}

void LobbyWindow::onNewGameRequested() {
    if (worldRequestPending_) {
        return;
    }
    worldRequestPending_ = true;
    worldService_->requestWorlds();
}

void LobbyWindow::onWorldsReady(std::vector<WorldSummary> worlds) {
    if (!worldRequestPending_) {
        return;
    }
    worldRequestPending_ = false;
    if (worlds.empty()) {
        QMessageBox::information(this, "Mundos no disponibles",
                                 "El servidor no ofrece mundos válidos.");
        return;
    }
    character_->startNewGame(worlds);
    navigateTo(ScreenId::Character);
}

void LobbyWindow::onWorldsFailed(ServiceError) {
    if (!worldRequestPending_) {
        return;
    }
    worldRequestPending_ = false;
    QMessageBox::warning(this, "Error de conexión",
                         "No se pudo obtener la lista de mundos del servidor.");
}

void LobbyWindow::onCharacterConfirmed(CharacterSelection selection) {
    core::SessionConfig session;
    session.partida = selection.gameName;
    session.personaje = selection.characterName;
    session.worldName = selection.worldName;
    acceptSelection(std::move(session));
}

void LobbyWindow::onSaveLoaded(SaveSummary save) {
    // El servidor ordena primero el personaje del username solicitado.
    const std::string character = save.players.empty() ? std::string() : save.players.front().name;
    core::SessionConfig session;
    session.partida = save.gameName;
    session.personaje = character;
    session.worldName = save.worldName;
    acceptSelection(std::move(session));
}

void LobbyWindow::onJoinAccepted(std::string code) {
    // La unión al server se hace en CharacterScreen, al confirmar el personaje.
    character_->startJoinGame(code);
    navigateTo(ScreenId::Character);
}
