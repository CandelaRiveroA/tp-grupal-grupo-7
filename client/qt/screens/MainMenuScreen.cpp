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

    setFocusPolicy(Qt::StrongFocus);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, TITLE_LOGO_TOP_Y, 0, TITLE_BUTTON_ROW_BOTTOM_MARGIN);
    layout->setSpacing(0);

    addTitleLogo(layout, assets_);
    layout->addStretch(1);

    auto* buttons = new QWidget(this);
    buttons->setObjectName("menuButtons");
    auto* row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(TITLE_BUTTON_SPACING);
    // cppcheck-suppress constVariablePointer
    auto* newGame = makeButton(LobbyAssets::TitleSprite::NewGame, "Nueva partida", "newButton");
    connect(newGame, &QAbstractButton::clicked, this, &MainMenuScreen::newGameRequested);
    row->addWidget(newGame);
    row->addWidget(makeNavButton(LobbyAssets::TitleSprite::Load, "Reanudar partida", "loadButton",
                                 ScreenId::SaveList));
    row->addWidget(makeNavButton(LobbyAssets::TitleSprite::Coop, "Unirse a partida", "coopButton",
                                 ScreenId::JoinCode));

    // cppcheck-suppress constVariablePointer
    auto* exit = makeButton(LobbyAssets::TitleSprite::Exit, "Salir", "exitButton");
    connect(exit, &QAbstractButton::clicked, this, &MainMenuScreen::exitRequested);
    row->addWidget(exit);
    layout->addWidget(buttons, 0, Qt::AlignHCenter);

    // placa del username arriba a la derecha fuera del layout.
    plate_ = new UsernamePlate(assets_.title().nameplate, this);
    plate_->move(TITLE_SCREEN_W - TITLE_PLATE_W - TITLE_PLATE_MARGIN, TITLE_PLATE_TOP_Y);
}

TitleButton* MainMenuScreen::makeButton(LobbyAssets::TitleSprite sprite,
                                        const QString& accessibleText, const QString& name) {
    auto* button = new TitleButton(assets_.titleButton(sprite), assets_.titleButtonHover(sprite),
                                   accessibleText, this);
    button->setObjectName(name);
    return button;
}

TitleButton* MainMenuScreen::makeNavButton(LobbyAssets::TitleSprite sprite,
                                           const QString& accessibleText, const QString& name,
                                           ScreenId target) {
    auto* button = makeButton(sprite, accessibleText, name);
    connect(button, &QAbstractButton::clicked, this,
            [this, target]() { emit requestNavigate(target); });
    return button;
}

void MainMenuScreen::onEnter() {
    // El foco es de la pantalla, no de un botón: así ninguno queda marcado al volver.
    setFocus(Qt::OtherFocusReason);
    plate_->setUsername(username());
    Screen::onEnter();
}
