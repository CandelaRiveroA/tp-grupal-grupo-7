#include "WelcomeView.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QListWidget>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimerEvent>
#include <QVBoxLayout>
#include <chrono>
#include <string>
#include <vector>

#include "qt_theme/CloudRects.h"
#include "qt_theme/TitleButton.h"
#include "qt_theme/TitleSpriteRects.h"
#include "world_model/WorldRepository.h"

#include "EditorUiConfig.h"
#include "NineSliceFrame.h"

WelcomeView::WelcomeView(const worldmodel::WorldRepository& repository,
                         const EditorUiConfig& uiConfig, QWidget* parent):
        QWidget(parent), repository_(repository) {
    const EditorUiLayout::Welcome& spec = uiConfig.layout().welcome;
    auto* heading = new QLabel(this);
    heading->setPixmap(QPixmap(spec.title));
    heading->setAlignment(Qt::AlignHCenter);

    auto* panel = new NineSliceFrame(uiConfig.layout().frame, this);
    panel->setObjectName("welcomePanel");

    emptyLabel_ = new QLabel(spec.emptyText, panel);
    emptyLabel_->setObjectName("welcomeEmpty");
    emptyLabel_->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);

    worlds_ = new QListWidget(panel);
    worlds_->setObjectName("worldList");

    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(spec.panelPadding);
    panelLayout->addWidget(emptyLabel_);
    panelLayout->addWidget(worlds_, 1);

    openButton_ = new TitleButton(QPixmap(spec.open.normal), QPixmap(spec.open.hover),
                                  spec.open.label, this);
    openButton_->setEnabled(false);
    auto* newButton = new TitleButton(QPixmap(spec.create.normal), QPixmap(spec.create.hover),
                                      spec.create.label, this);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(spec.margins);
    layout->setSpacing(spec.spacing);
    layout->addStretch();
    layout->addWidget(heading, 0, Qt::AlignHCenter);
    layout->addWidget(panel, 1, Qt::AlignHCenter);
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(TITLE_BUTTON_SPACING);
    buttons->addStretch();
    buttons->addWidget(openButton_);
    buttons->addWidget(newButton);
    buttons->addStretch();
    layout->addLayout(buttons);
    layout->addStretch();

    connect(worlds_, &QListWidget::itemSelectionChanged, this,
            [this] { openButton_->setEnabled(!selectedName().empty()); });
    const auto openSelected = [this] {
        const std::string name = selectedName();
        if (!name.empty()) {
            emit openWorldRequested(name);
        }
    };
    connect(worlds_, &QListWidget::itemDoubleClicked, this, openSelected);
    connect(openButton_, &QAbstractButton::clicked, this, openSelected);
    connect(newButton, &QAbstractButton::clicked, this, &WelcomeView::newWorldRequested);
}

void WelcomeView::refresh() {
    worlds_->clear();
    const std::vector<worldmodel::WorldName> names = repository_.listWorlds();
    emptyLabel_->setVisible(names.empty());
    worlds_->setVisible(!names.empty());
    for (const worldmodel::WorldName& name: names) {
        auto* item = new QListWidgetItem(QString::fromStdString(name));
        item->setData(Qt::UserRole, QString::fromStdString(name));
        worlds_->addItem(item);
    }
}

void WelcomeView::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    backdrop_.paint(painter);
    QWidget::paintEvent(event);
}

void WelcomeView::resizeEvent(QResizeEvent* event) {
    backdrop_.resize(event->size());
    QWidget::resizeEvent(event);
}

void WelcomeView::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!cloudTimer_.isActive()) {
        cloudTimer_.start(CLOUD_ANIMATION_TICK_MS, this);
    }
}

void WelcomeView::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    if (cloudTimer_.isActive()) {
        cloudTimer_.stop();
    }
}

void WelcomeView::timerEvent(QTimerEvent* event) {
    if (event->timerId() == cloudTimer_.timerId()) {
        backdrop_.step(
                std::chrono::duration<float>(std::chrono::milliseconds(CLOUD_ANIMATION_TICK_MS))
                        .count());
        update();
        return;
    }
    QWidget::timerEvent(event);
}

std::string WelcomeView::selectedName() const {
    const QListWidgetItem* item = worlds_->currentItem();
    if (item == nullptr) {
        return {};
    }
    return item->data(Qt::UserRole).toString().toStdString();
}
