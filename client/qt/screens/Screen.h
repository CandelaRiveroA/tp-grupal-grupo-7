#pragma once

#include <QBasicTimer>
#include <QWidget>
#include <string>

#include "qt_theme/TitleBackdrop.h"

class LobbyAssets;
class QBoxLayout;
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

// Base de las pantallas del lobby: LobbyWindow las apila y llama a onEnter()/onExit()
// al cambiar de página. Todas comparten el cielo con nubes.
class Screen: public QWidget {
    Q_OBJECT

public:
    explicit Screen(QWidget* parent = nullptr);

    virtual void onEnter();
    virtual void onExit();
    // A dónde lleva "Volver" (solo en pantallas con addBackButton).
    virtual ScreenId backTarget() const;

    // Usuario confirmado en el lobby; lo empuja LobbyWindow antes de onEnter().
    void setUsername(std::string newUsername);

signals:
    // La pantalla pide ir a otra; no la muestra ella misma.
    void requestNavigate(ScreenId id);
    // Volver (botón o Esc): el shell corta lo pendiente y va a backTarget().
    void backRequested();

protected:
    const std::string& username() const;
    void addTitleLogo(QVBoxLayout* layout, const LobbyAssets& assets);
    TitleButton* addBackButton(QVBoxLayout* layout, const LobbyAssets& assets);
    // Texto de carga/vacío/error, oculto hasta que la pantalla lo muestre.
    QLabel* addStatusLabel(QBoxLayout* layout);

    // Pinta el cielo. Las subclases que pinten encima lo llaman primero.
    void paintEvent(QPaintEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    std::string username_;
    TitleBackdrop backdrop_;
    QBasicTimer cloudTimer_;
};
