#include "Screen.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QShortcut>
#include <QTimerEvent>
#include <QVBoxLayout>
#include <string>
#include <utility>

#include "qt/theme/LobbyAssets.h"
#include "qt_theme/CloudRects.h"
#include "qt_theme/TitleButton.h"
#include "qt_theme/TitleSpriteRects.h"

Screen::Screen(QWidget* parent): QWidget(parent) {}

void Screen::onEnter() { cloudTimer_.start(CLOUD_ANIMATION_TICK_MS, this); }

void Screen::onExit() { cloudTimer_.stop(); }

ScreenId Screen::backTarget() const { return ScreenId::MainMenu; }

void Screen::setUsername(std::string newUsername) { username_ = std::move(newUsername); }

const std::string& Screen::username() const { return username_; }

void Screen::addTitleLogo(QVBoxLayout* layout, const LobbyAssets& assets) {
    auto* logo = new QLabel(this);
    logo->setObjectName("gameLogo");
    logo->setPixmap(assets.title().logo);
    logo->setFixedSize(TITLE_LOGO_W, TITLE_LOGO_H);
    logo->setAlignment(Qt::AlignCenter);
    layout->addWidget(logo, 0, Qt::AlignHCenter);
}

QLabel* Screen::addStatusLabel(QBoxLayout* layout) {
    auto* status = new QLabel(layout->parentWidget());
    status->setObjectName("screenStatus");
    status->setAlignment(Qt::AlignCenter);
    status->setWordWrap(true);
    status->setVisible(false);
    layout->addWidget(status);
    return status;
}

TitleButton* Screen::addBackButton(QVBoxLayout* layout, const LobbyAssets& assets) {
    auto* buttons = new QHBoxLayout();
    auto* back = new TitleButton(assets.title().back, assets.title().backHover, "Volver", this);
    back->setObjectName("backButton");
    connect(back, &QAbstractButton::clicked, this, &Screen::backRequested);
    // Esc es el mismo botón: si la pantalla lo deshabilita, Esc tampoco vuelve.
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), back);
    connect(escape, &QShortcut::activated, back, &QAbstractButton::click);
    buttons->addStretch();
    buttons->addWidget(back);
    layout->addLayout(buttons);
    return back;
}

void Screen::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    backdrop_.paint(painter);
    QWidget::paintEvent(event);
}

void Screen::timerEvent(QTimerEvent* event) {
    if (event->timerId() == cloudTimer_.timerId()) {
        backdrop_.step(float(CLOUD_ANIMATION_TICK_MS) / 1000.0f);
        update();
        return;
    }
    QWidget::timerEvent(event);
}
