#include "MainMenuScreen.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include "qt/theme/LobbyAssets.h"
#include "qt/widgets/UsernamePlate.h"
#include "qt_theme/TitleButton.h"
#include "qt_theme/TitleSpriteRects.h"

MainMenuScreen::MainMenuScreen(const LobbyAssets& assets, QWidget* parent):
        Screen(parent), assets_(assets), plate_(nullptr) {
    setObjectName("mainMenu");

    // La pantalla toma el foco al mostrarse (y no un boton)
    setFocusPolicy(Qt::StrongFocus);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, TITLE_LOGO_TOP_Y, 0, TITLE_BUTTON_ROW_BOTTOM_MARGIN);
    layout->setSpacing(0);

    addTitleLogo(layout, assets_);
    layout->addStretch(1);

    // Botones sprite
    auto* buttons = new QWidget(this);
    buttons->setObjectName("menuButtons");
    auto* row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(TITLE_BUTTON_SPACING);
    auto* newGame = makeButton(0, "Nueva partida", "newButton");
    connect(newGame, &QAbstractButton::clicked, this, &MainMenuScreen::newGameRequested);
    row->addWidget(newGame);
    row->addWidget(makeNavButton(1, "Reanudar partida", "loadButton", ScreenId::SaveList));
    row->addWidget(makeNavButton(2, "Unirse a partida", "coopButton", ScreenId::JoinCode));

    auto* exit = makeButton(3, "Salir", "exitButton");
    connect(exit, &QAbstractButton::clicked, this, &MainMenuScreen::exitRequested);
    row->addWidget(exit);
    layout->addWidget(buttons, 0, Qt::AlignHCenter);

    // placa del username arriba a la derecha fuera del layout.
    plate_ = new UsernamePlate(assets_.title().nameplate, this);
    plate_->move(TITLE_SCREEN_W - TITLE_PLATE_W - TITLE_PLATE_MARGIN, TITLE_PLATE_TOP_Y);
}

TitleButton* MainMenuScreen::makeButton(int spriteIndex, const QString& accessibleText,
                                        const QString& name) {
    auto* button = new TitleButton(assets_.titleButton(spriteIndex),
                                   assets_.titleButtonHover(spriteIndex), accessibleText, this);
    button->setObjectName(name);
    return button;
}

TitleButton* MainMenuScreen::makeNavButton(int spriteIndex, const QString& accessibleText,
                                           const QString& name, ScreenId target) {
    auto* button = makeButton(spriteIndex, accessibleText, name);
    connect(button, &QAbstractButton::clicked, this,
            [this, target]() { emit requestNavigate(target); });
    return button;
}

void MainMenuScreen::onEnter() {
    // Al volver devuelve el foco a la pantalla para no dejar ningun boton marcado.
    setFocus(Qt::OtherFocusReason);
    plate_->setUsername(username());
    Screen::onEnter();
}
