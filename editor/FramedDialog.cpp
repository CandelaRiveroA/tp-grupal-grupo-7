#include "FramedDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QVBoxLayout>

#include "qt_theme/GameCursor.h"

#include "EditorUiConfig.h"
#include "NineSliceFrame.h"

FramedDialog::FramedDialog(const QString& title, const EditorUiConfig& uiConfig, QWidget* parent):
        QDialog(parent) {
    setWindowTitle(title);
    setCursor(GameCursor().cursor());

    frame_ = new NineSliceFrame(uiConfig.layout().frame, this);
    contentLayout_ = new QVBoxLayout(frame_);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(frame_);
}

QWidget* FramedDialog::frameWidget() const { return frame_; }

void FramedDialog::addLayout(QLayout* layout) { contentLayout_->addLayout(layout); }

void FramedDialog::addWidget(QWidget* widget) { contentLayout_->addWidget(widget); }

QLabel* FramedDialog::addText(const QString& text) {
    auto* label = new QLabel(text, frame_);
    label->setObjectName("editorDialogText");
    label->setWordWrap(true);
    contentLayout_->addWidget(label);
    return label;
}

QLabel* FramedDialog::addValidityHint() {
    hintLabel_ = addText(QString());
    hintLabel_->setObjectName("validityHint");
    hintLabel_->setWordWrap(false);
    return hintLabel_;
}

QPushButton* FramedDialog::addAcceptRow(const QString& acceptText) {
    acceptButton_ = makeButton(acceptText);
    acceptButton_->setAutoDefault(true);
    acceptButton_->setDefault(true);
    connect(acceptButton_, &QPushButton::clicked, this, &QDialog::accept);

    auto* row = new QHBoxLayout;
    row->addStretch();
    row->addWidget(acceptButton_);
    contentLayout_->addLayout(row);
    return acceptButton_;
}

QPushButton* FramedDialog::addAcceptCancelRow(const QString& acceptText, const QString& cancelText,
                                              DefaultButton defaultButton) {
    QPushButton* cancelButton = makeButton(cancelText);
    acceptButton_ = makeButton(acceptText);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(acceptButton_, &QPushButton::clicked, this, &QDialog::accept);
    QPushButton* defaultTarget =
            defaultButton == DefaultButton::Accept ? acceptButton_ : cancelButton;
    defaultTarget->setAutoDefault(true);
    defaultTarget->setDefault(true);

    auto* row = new QHBoxLayout;
    row->addStretch();
    row->addWidget(cancelButton);
    row->addWidget(acceptButton_);
    contentLayout_->addLayout(row);
    return acceptButton_;
}

void FramedDialog::setAcceptHint(const QString& hint) {
    if (hintLabel_ != nullptr) {
        hintLabel_->setText(hint);
    }
    if (acceptButton_ != nullptr) {
        acceptButton_->setEnabled(hint.isEmpty());
    }
}

int FramedDialog::exec() {
    setFixedSize(sizeHint());
    return QDialog::exec();
}

QPushButton* FramedDialog::makeButton(const QString& text) {
    auto* button = new QPushButton(text, frame_);
    button->setObjectName("editorButton");
    button->setAutoDefault(false);
    return button;
}
