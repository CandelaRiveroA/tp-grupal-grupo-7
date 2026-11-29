#pragma once

#include <QWidget>
#include <map>
#include <optional>
#include <string>

#include "common/model/draft/WorldSummary.h"
#include "core/MusicTrack.h"
#include "core/SessionConfig.h"
#include "qt/screens/Screen.h"
#include "qt/theme/LobbyAssets.h"

namespace core {
class MusicControl;
class WindowConfig;
}  // namespace core

namespace world {
class CharacterCatalog;
struct CharacterPalettes;
}  // namespace world

class CharacterScreen;
class NetworkSessionService;
class NetworkWorldService;
class QStackedWidget;
struct CharacterSelection;
struct SaveSummary;

// Shell del lobby: contiene las pantallas, navega entre ellas y entrega el
// resultado a Application. No tiene lógica de juego ni red.
class LobbyWindow: public QWidget {
    Q_OBJECT

public:
    LobbyWindow(const core::WindowConfig& config, const world::CharacterCatalog& characters,
                const world::CharacterPalettes& palettes, core::MusicControl* music = nullptr,
                QWidget* parent = nullptr);

    // Resultado del lobby (transfiere la conexión en la primera llamada).
    // Vacío si el usuario cerró sin confirmar.
    std::optional<core::SessionConfig> result();

private:
    core::MusicControl* music_;
    std::map<ScreenId, core::MusicTrack> screenMusic_;
    LobbyAssets assets_;
    QStackedWidget* stack_;
    std::map<ScreenId, Screen*> screens_;
    Screen* current_;
    // Se usa después de construirla: recibe los mundos antes de navegar.
    CharacterScreen* character_;
    NetworkWorldService* worldService_;
    bool worldRequestPending_;
    NetworkSessionService* sessions_;
    std::optional<core::SessionConfig> selection_;
    std::string username_;

    void playMusicFor(ScreenId id);
    void registerScreen(ScreenId id, Screen* screen);
    void navigateTo(ScreenId id);
    void goBack();
    void acceptSelection(core::SessionConfig session);
    void onUsernameConfirmed(std::string username);
    void onNewGameRequested();
    void onCharacterConfirmed(CharacterSelection selection);
    void onSaveLoaded(SaveSummary save);
    void onJoinAccepted(std::string code);
};
