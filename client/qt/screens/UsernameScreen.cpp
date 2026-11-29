#include "UsernameScreen.h"

#include <QVBoxLayout>

#include "qt/theme/LobbyConstants.h"
#include "qt/widgets/PromptForm.h"
#include "qt_theme/TitleSpriteRects.h"

UsernameScreen::UsernameScreen(const LobbyAssets& assets, QWidget* parent):
        Screen(parent), form_(nullptr) {
    setObjectName("username");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, TITLE_LOGO_TOP_Y, 0, 0);
    layout->setSpacing(0);

    addTitleLogo(layout, assets);
    layout->addSpacing(LobbyConstants::kUsernameLogoFormGap);

    form_ = new PromptForm(assets, "Ingresá tu usuario", "usernamePrompt", "usernameInput", this);
    form_->setObjectName("usernameForm");
    layout->addWidget(form_);
    layout->addStretch();

    connect(form_, &PromptForm::submitted, this, &UsernameScreen::usernameConfirmed);
}

void UsernameScreen::onEnter() {
    form_->focusInput();
    Screen::onEnter();
}

std::optional<ScreenId> UsernameScreen::backTarget() const { return std::nullopt; }
