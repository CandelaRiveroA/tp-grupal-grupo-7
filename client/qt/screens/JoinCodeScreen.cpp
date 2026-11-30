#include "JoinCodeScreen.h"

#include <QPainter>
#include <QVBoxLayout>

#include "qt/theme/JoinCodeRects.h"
#include "qt/theme/LobbyConstants.h"
#include "qt/widgets/PromptForm.h"

JoinCodeScreen::JoinCodeScreen(const LobbyAssets& assets, QWidget* parent):
        Screen(parent), form_(nullptr) {
    setObjectName("joinCode");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(JoinCodeRects::kMarginLeft, JoinCodeRects::kMarginTop,
                               LobbyConstants::kScreenMarginRight,
                               LobbyConstants::kScreenMarginBottom);

    auto* central = new QWidget(this);
    auto* centralLayout = new QVBoxLayout(central);

    centralLayout->setSpacing(0);
    centralLayout->setContentsMargins(0, 0, JoinCodeRects::kCentralRightMargin, 0);
    layout->addWidget(central);

    centralLayout->addSpacing(JoinCodeRects::kScrollTopY - JoinCodeRects::kMarginTop);

    form_ = new PromptForm(assets, "Ingresá el código de invitación...", central);
    centralLayout->addWidget(form_);
    layout->addStretch();

    addBackButton(layout, assets);

    connect(form_, &PromptForm::submitted, this, &JoinCodeScreen::joinAccepted);
}

void JoinCodeScreen::onEnter() {
    form_->focusInput();
    Screen::onEnter();
}

void JoinCodeScreen::paintEvent(QPaintEvent* event) {
    Screen::paintEvent(event);
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, JoinCodeRects::kBackdropDimAlpha));
}
