#pragma once

#include <QString>
#include <optional>
#include <string>
#include <vector>

#include "common/model/draft/SaveSummary.h"
#include "qt/screens/CharacterSelection.h"
#include "qt/screens/Screen.h"
#include "qt/services/ServiceError.h"
#include "qt/services/ServiceErrorMessages.h"
#include "qt/widgets/AsyncStateView.h"

class LobbyAssets;
class PromptForm;
class QLabel;
class QPaintEvent;
class SaveService;
class SessionService;
class TitleButton;

// Pantalla de código de invitación: busca si el usuario ya tiene personaje
// guardado para ese código; si hay entra directo, si no pasa a crearlo.
class JoinCodeScreen: public Screen {
    Q_OBJECT

public:
    JoinCodeScreen(const LobbyAssets& assets, SaveService* saves, SessionService* sessions,
                   QWidget* parent = nullptr);

    void onEnter() override;
    void onExit() override;

signals:
    void joinAccepted(std::string code);
    void characterConfirmed(CharacterSelection selection);

private:
    enum class Pending { None, Searching, Joining };

    SaveService* saveService_;
    SessionService* sessionService_;

    PromptForm* form_ = nullptr;
    QLabel* status_ = nullptr;
    TitleButton* backButton_ = nullptr;

    AsyncStateView states_;
    ServiceErrorMessages errorMessages_;

    const QString searchStatus_;
    const QString joinStatus_;
    const QString searchFallbackError_;
    const QString joinFallbackError_;

    Pending pending_ = Pending::None;
    std::string code_;
    std::optional<SavePlayer> savedPlayer_;

    void paintEvent(QPaintEvent* event) override;
    void onCodeSubmitted(std::string code);
    void onSavesReady(std::vector<SaveSummary> saves);
    void onSavesFailed(ServiceError error);
    void onGameJoined(const std::string& gameName, const std::string& worldName);
    void onSessionFailed(ServiceError error);
    void showState(ScreenState state, const QString& message);
    void setBusy(bool busy);
    void resetState();
};
