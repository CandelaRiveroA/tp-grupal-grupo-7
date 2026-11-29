#include "WorldButton.h"

#include <QEnterEvent>
#include <QEvent>
#include <QPaintEvent>
#include <QPainter>

#include "qt/theme/LobbyAssets.h"
#include "qt/theme/WorldSpriteRects.h"

WorldButton::WorldButton(const WorldSummary& world, std::uint32_t iconId, const LobbyAssets& assets,
                         QWidget* parent):
        QAbstractButton(parent), world_(world), iconId_(iconId), assets_(assets) {
    setObjectName("worldButton");
    setCheckable(true);
    setAttribute(Qt::WA_Hover);
    setFixedSize(WorldSpriteRects::kWorldButtonWidth, WorldSpriteRects::kWorldButtonHeight);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QString::fromStdString(world_.name));
    if (!world_.description.empty()) {
        setAccessibleDescription(QString::fromStdString(world_.description));
    }
    setToolTip(makeToolTip());
}

const WorldSummary& WorldButton::world() const { return world_; }

void WorldButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (!isEnabled()) {
        painter.setOpacity(WorldSpriteRects::kDisabledOpacity);
    }
    if (underMouse() || hasFocus()) {
        painter.drawPixmap(WorldSpriteRects::kIconOffsetX, WorldSpriteRects::kIconOffsetY,
                           assets_.worldHoverIconFor(iconId_));
    } else {
        painter.drawPixmap(WorldSpriteRects::kIconOffsetX, WorldSpriteRects::kIconOffsetY,
                           assets_.worldIconFor(iconId_));
    }
    if (isChecked()) {
        painter.drawPixmap(WorldSpriteRects::kIconOffsetX, WorldSpriteRects::kIconOffsetY,
                           assets_.worldSelectedBorder());
    }
}

void WorldButton::enterEvent(QEnterEvent* event) {
    QAbstractButton::enterEvent(event);
    update();
}

void WorldButton::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    update();
}

QString WorldButton::makeToolTip() const {
    const QString name = QString::fromStdString(world_.name).toHtmlEscaped();
    const QString description =
            QString::fromStdString(world_.description).trimmed().toHtmlEscaped();
    if (description.isEmpty()) {
        return QString("<b>%1</b>").arg(name);
    }
    return QString("<b>%1</b><br/>%2").arg(name, description);
}
