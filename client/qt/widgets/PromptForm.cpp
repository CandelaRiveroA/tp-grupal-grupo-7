#include "PromptForm.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "qt/theme/JoinCodeRects.h"
#include "qt/theme/LobbyAssets.h"
#include "qt/widgets/InputBox.h"
#include "qt_theme/TitleButton.h"

PromptForm::PromptForm(const LobbyAssets& assets, const QString& prompt,
                       const QString& promptObjectName, const QString& inputObjectName,
                       QWidget* parent):
        QWidget(parent), box_(nullptr), ok_(nullptr) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* banner = new QLabel(this);
    banner->setObjectName("scrollBanner");
    const QPixmap& scroll = assets.joinCode().scrollBanner;
    banner->setPixmap(scroll);
    banner->setFixedSize(scroll.size());
    auto* bannerLayout = new QVBoxLayout(banner);
    bannerLayout->setContentsMargins(8, 2, 8, 2);
    auto* promptLabel = new QLabel(prompt, banner);
    promptLabel->setObjectName(promptObjectName);
    promptLabel->setAlignment(Qt::AlignCenter);
    bannerLayout->addWidget(promptLabel);
    layout->addWidget(banner, 0, Qt::AlignHCenter);
    layout->addSpacing(JoinCodeRects::kScrollRowGap);

    auto* row = new QHBoxLayout();
    row->setSpacing(JoinCodeRects::kInputOkGap);
    box_ = new InputBox(assets.joinCode().inputBox,
                        QMargins(JoinCodeRects::kInputPadLeft, JoinCodeRects::kInputPadTop,
                                 JoinCodeRects::kInputPadRight, JoinCodeRects::kInputPadBottom),
                        this);
    box_->edit()->setObjectName(inputObjectName);

    ok_ = new TitleButton(assets.joinCode().okButton, assets.joinCode().okButtonHover, "OK", this);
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
