#pragma once

#include <QString>
#include <cstdint>
#include <optional>
#include <vector>

#include "common/model/draft/SaveSummary.h"
#include "qt/screens/Screen.h"
#include "qt/services/SaveService.h"
#include "qt/services/ServiceError.h"
#include "qt/services/ServiceErrorMessages.h"
#include "qt/widgets/AsyncStateView.h"

class CharacterLayerSource;
class LobbyAssets;
class QButtonGroup;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class SessionService;
class TitleButton;

// Pantalla "Reanudar partida": lista las partidas (SaveService) y al elegir una la
// carga con SessionService; el shell arma el SessionConfig y cierra.
class SaveListScreen: public Screen {
    Q_OBJECT

public:
    SaveListScreen(const LobbyAssets& assets, SaveService* saves, SessionService* sessions,
                   const CharacterLayerSource& source, QWidget* parent = nullptr);

    void onEnter() override;
    void onExit() override;

signals:
    // El usuario pidió cargar una partida y el servicio la aceptó.
    void saveLoaded(SaveSummary save);

private:
    // Pedido en vuelo; mientras haya uno, la lista no acepta otro.
    enum class Pending { None, Loading, Selecting, Deleting };

    const LobbyAssets& assets_;
    SaveService* saveService_;
    SessionService* sessionService_;
    const CharacterLayerSource& source_;

    QScrollArea* scroll_ = nullptr;
    QWidget* rowsHost_ = nullptr;
    QVBoxLayout* rowsLayout_ = nullptr;
    QButtonGroup* group_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* retry_ = nullptr;
    QLabel* window_ = nullptr;
    TitleButton* scrollUp_ = nullptr;
    TitleButton* scrollDown_ = nullptr;
    TitleButton* backButton_ = nullptr;

    AsyncStateView states_;
    ServiceErrorMessages errorMessages_;

    std::vector<SaveSummary> saves_;
    // Fila que se está cargando (solo con Pending::Selecting).
    std::optional<int> selectedSave_;
    Pending pending_ = Pending::None;

    void requestSaves();
    void showSaves(std::vector<SaveSummary> saves);
    void renderRows();
    void showError(ServiceError error);
    void showState(ScreenState state, const QString& message);
    void updateNavigation();
    void scrollBy(int rows);
    void clearRows();
    QWidget* makeRow(const SaveSummary& save, int index);
    void onRowClicked(int index);
    void onGameLoaded();
    void onSessionFailed(ServiceError error);
    void onDeleteClicked(std::uint32_t saveId);
    void onSaveDeleted(std::uint32_t saveId);
    void onDeleteFailed(ServiceError error);
};
