#pragma once

#include <QString>

#include "qt/screens/Screen.h"

class LobbyAssets;
class TitleButton;
class UsernamePlate;

class MainMenuScreen: public Screen {
    Q_OBJECT

public:
    explicit MainMenuScreen(const LobbyAssets& assets, QWidget* parent = nullptr);

    // Toma el foco al mostrarse; las nubes las maneja la base.
    void onEnter() override;

signals:
    // "Salir" no navega a ninguna pantalla: el shell decide cómo cerrar.
    void exitRequested();

    void newGameRequested();

private:
    TitleButton* makeButton(int spriteIndex, const QString& accessibleText, const QString& name);
    TitleButton* makeNavButton(int spriteIndex, const QString& accessibleText, const QString& name,
                               ScreenId target);

    const LobbyAssets& assets_;
    UsernamePlate* plate_;
};
