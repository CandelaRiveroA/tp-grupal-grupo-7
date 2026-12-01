#include "PromptForm.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "qt/theme/LobbyAssets.h"
#include "qt/theme/PromptRects.h"
#include "qt/widgets/InputBox.h"
#include "qt_theme/TitleButton.h"

PromptForm::PromptForm(const LobbyAssets& assets, const QString& prompt, QWidget* parent):
        QWidget(parent), box_(nullptr), ok_(nullptr) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* banner = new QLabel(this);
    banner->setObjectName("scrollBanner");
    const QPixmap& scroll = assets.prompt().scrollBanner;
    banner->setPixmap(scroll);
    banner->setFixedSize(scroll.size());
    auto* bannerLayout = new QVBoxLayout(banner);
    bannerLayout->setContentsMargins(PromptRects::kBannerPadX, PromptRects::kBannerPadY,
                                     PromptRects::kBannerPadX, PromptRects::kBannerPadY);
    auto* promptLabel = new QLabel(prompt, banner);
    promptLabel->setObjectName("promptLabel");
    promptLabel->setAlignment(Qt::AlignCenter);
    bannerLayout->addWidget(promptLabel);
    layout->addWidget(banner, 0, Qt::AlignHCenter);
    layout->addSpacing(PromptRects::kScrollRowGap);

    auto* row = new QHBoxLayout();
    row->setSpacing(PromptRects::kInputOkGap);
    box_ = new InputBox(assets.prompt().inputBox,
                        QMargins(PromptRects::kInputPadLeft, PromptRects::kInputPadTop,
                                 PromptRects::kInputPadRight, PromptRects::kInputPadBottom),
                        this);
    box_->edit()->setObjectName("promptInput");

    ok_ = new TitleButton(assets.prompt().okButton, assets.prompt().okButtonHover, "OK", this);
    ok_->setObjectName("okButton");
    ok_->setEnabled(false);

    row->addStretch();
    row->addWidget(box_);
    row->addWidget(ok_, 0, Qt::AlignVCenter);
    row->addStretch();
    layout->addLayout(row);

    connect(box_->edit(), &QLineEdit::textChanged, this, &PromptForm::updateSubmitState);
    connect(box_->edit(), &QLineEdit::returnPressed, this, &PromptForm::submit);
    connect(ok_, &QAbstractButton::clicked, this, &PromptForm::submit);
}

void PromptForm::focusInput() { box_->edit()->setFocus(); }

bool PromptForm::canSubmit() const { return !box_->edit()->text().trimmed().isEmpty(); }

void PromptForm::updateSubmitState() { ok_->setEnabled(canSubmit()); }

void PromptForm::submit() {
    if (!canSubmit()) {
        return;
    }
    emit submitted(box_->edit()->text().trimmed().toStdString());
}
