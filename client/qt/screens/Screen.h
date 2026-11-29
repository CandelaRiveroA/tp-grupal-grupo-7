#pragma once

#include <QBasicTimer>
#include <QWidget>
#include <optional>
#include <string>

#include "qt_theme/TitleBackdrop.h"

class LobbyAssets;
class QLabel;
class QVBoxLayout;
class TitleButton;

enum class ScreenId {
    Username,
    MainMenu,
    Character,
    SaveList,
    JoinCode,
};

// Estado de una pantalla que espera datos de un servicio asíncrono.
// No todas las pantallas usan todos los valores.
enum class ScreenState {
    Idle,
    Loading,
    Ready,
    Empty,
    Error,
};

// Base de las pantallas del lobby. El shell la muestra dentro de un
// QStackedWidget y llama a onEnter()/onExit() al cambiar de página.
// Todas comparten el cielo con la deriva de nubes.
class Screen: public QWidget {
    Q_OBJECT

public:
    explicit Screen(QWidget* parent = nullptr);

    virtual void onEnter();
    virtual void onExit();
    virtual std::optional<ScreenId> backTarget() const;

    // Usuario confirmado en el lobby; lo empuja LobbyWindow antes de onEnter().
    void setUsername(std::string newUsername);

signals:
    // La pantalla pide ir a otra; no la muestra ella misma.
    void requestNavigate(ScreenId id);

protected:
    const std::string& username() const;
    QLabel* addTitleLogo(QVBoxLayout* layout, const LobbyAssets& assets);
    TitleButton* addBackButton(QVBoxLayout* layout, const LobbyAssets& assets);

    // Pinta el cielo. Las subclases que pinten encima lo llaman primero.
    void paintEvent(QPaintEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    std::string username_;
    TitleBackdrop backdrop_;
    QBasicTimer cloudTimer_;
};
