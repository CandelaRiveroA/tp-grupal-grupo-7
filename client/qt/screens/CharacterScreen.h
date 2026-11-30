#pragma once

#include <QString>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "common/model/draft/CharacterAppearance.h"
#include "common/model/draft/WorldSummary.h"
#include "qt/screens/Screen.h"
#include "qt/services/ServiceError.h"
#include "qt/services/ServiceErrorMessages.h"
#include "qt/widgets/AsyncStateView.h"

class CharacterAppearanceEditor;
class CharacterLayerSource;
class LobbyAssets;
class QFrame;
class QLabel;
class QLineEdit;
class QVBoxLayout;
class SessionService;
class TitleButton;
class WorldSelectorWidget;

// Lo que eligió el usuario. El shell lo combina con el mundo para armar el
// GameSelection que recibe SessionService.
struct CharacterSelection {
    std::string characterName;
    std::string gameName;
    std::string worldName;
    CharacterAppearance appearance;
};

class CharacterScreen: public Screen {
    Q_OBJECT

public:
    CharacterScreen(const LobbyAssets& assets, SessionService* session,
                    const CharacterLayerSource& source, QWidget* parent = nullptr);

    // El shell llama antes de navegar: el selector muestra los mundos a la
    // derecha, el primero queda elegido y se limpia el borrador.
    void startNewGame(const std::vector<WorldSummary>& worlds);

    // El shell llama antes de navegar: la partida y el mundo ya los definió el
    // anfitrión. Volver lleva a la pantalla del código.
    void startJoinGame(const std::string& inviteCode);

    void onEnter() override;
    void onExit() override;
    ScreenId backTarget() const override;

signals:
    void characterConfirmed(CharacterSelection selection);

private:
    // Modo de la pantalla: nueva partida (partida + mundo a cargo del
    // jugador) o unirse (partida y mundo ya definidos por el anfitrión).
    enum class Mode { NewGame, JoinGame };

    struct ModeSpec {
        ScreenId backTarget;
        QString submitText;
        QString loadingText;
        QString fallbackError;
        bool choosesGameAndWorld = false;
        // Pedido al servicio que dispara "Crear"/"Aceptar".
        void (CharacterScreen::*send)() = nullptr;
    };

    const LobbyAssets& assets_;
    SessionService* session_;

    CharacterAppearanceEditor* editor_ = nullptr;

    QFrame* content_ = nullptr;
    QLabel* worldLabel_ = nullptr;
    QLabel* worldPlayersLabel_ = nullptr;
    WorldSelectorWidget* worldSelector_ = nullptr;
    QLineEdit* characterName_ = nullptr;
    QLineEdit* gameName_ = nullptr;
    TitleButton* create_ = nullptr;
    TitleButton* backButton_ = nullptr;
    QLabel* status_ = nullptr;
    AsyncStateView states_;
    ServiceErrorMessages errorMessages_;
    std::map<Mode, ModeSpec> modeSpecs_;

    CharacterSelection selection_;
    std::string inviteCode_;
    std::optional<WorldSummary> world_;

    Mode mode_ = Mode::NewGame;
    // Un pedido de sesión en vuelo: bloquea reenvío y respuestas tardías.
    bool submitting_ = false;

    void buildModeSpecs();
    void buildUi();
    QWidget* makeFormColumn();
    QLineEdit* makeInputRow(QVBoxLayout* layout, QWidget* parent, const QString& label,
                            const QString& objectName, int maxLength);
    void updateValidation();
    void submit();
    void sendCreate();
    void sendJoin();
    void onCreated();
    void onJoined(const std::string& gameName, const std::string& worldName);
    void onSessionFailed(ServiceError error);
    void onWorldSelected(WorldSummary world);
    void updateWorldInfo();
    void resetDraft();
    void showState(ScreenState state, const QString& message);
    bool canSubmit() const;
};
