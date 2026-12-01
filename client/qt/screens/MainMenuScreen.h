#pragma once

#include <QString>

#include "qt/screens/Screen.h"
#include "qt/theme/LobbyAssets.h"

class TitleButton;
class UsernamePlate;

class MainMenuScreen: public Screen {
    Q_OBJECT

public:
    explicit MainMenuScreen(const LobbyAssets& assets, QWidget* parent = nullptr);

    void onEnter() override;

signals:
    // "Salir" no navega a ninguna pantalla: el shell decide cómo cerrar.
    void exitRequested();

    void newGameRequested();

private:
    TitleButton* makeButton(LobbyAssets::TitleSprite sprite, const QString& accessibleText,
                            const QString& name);
    TitleButton* makeNavButton(LobbyAssets::TitleSprite sprite, const QString& accessibleText,
                               const QString& name, ScreenId target);

    const LobbyAssets& assets_;
    UsernamePlate* plate_;
};
