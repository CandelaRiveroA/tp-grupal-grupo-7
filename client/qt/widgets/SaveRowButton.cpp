#include "SaveRowButton.h"

#include <QEnterEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

#include "common/model/draft/SaveSummary.h"
#include "qt/services/CharacterLayerSource.h"
#include "qt/theme/LobbyAssets.h"
#include "qt/theme/SaveListRects.h"
#include "qt/widgets/CharacterPreview.h"
#include "qt_theme/TitleButton.h"

SaveRowButton::SaveRowButton(const SaveSummary& save, int rowNumber,
                             const CharacterLayerSource* source, const LobbyAssets& assets,
                             QWidget* parent):
        QAbstractButton(parent), assets_(assets) {
    const QString name = QString::fromStdString(save.gameName);
    const QString player =
            save.players.empty() ? QString() : QString::fromStdString(save.players.front().name);
    const QString date = QString::fromStdString(save.inGameDate);

    setObjectName("saveRow");
    setAccessibleName(name);
    setToolTip(name);
    setFixedSize(SaveListRects::kRowW, SaveListRects::kRowH);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);

    auto* line = new QHBoxLayout(this);
    line->setContentsMargins(SaveListRects::kRowMarginLeft, SaveListRects::kRowMarginTop,
                             SaveListRects::kRowMarginRight, SaveListRects::kRowMarginBottom);
    line->setSpacing(SaveListRects::kRowSpacing);

    auto* index = new QLabel(QString("%1.").arg(rowNumber), this);
    index->setObjectName("saveIndex");
    index->setAttribute(Qt::WA_TransparentForMouseEvents);
    line->addWidget(index, 0, Qt::AlignTop);

    auto* portrait = new CharacterPreview(source, this);
    portrait->setAttribute(Qt::WA_TransparentForMouseEvents);
    portrait->setAppearance(save.players.empty() ? CharacterAppearance{} :
                                                   save.players.front().appearance);
    portrait->setFixedSize(SaveListRects::kPortraitW, SaveListRects::kPortraitH);
    line->addWidget(portrait, 0, Qt::AlignVCenter);

    auto* left = new QVBoxLayout();
    left->setSpacing(SaveListRects::kRowTextGap);
    if (!player.isEmpty()) {
        auto* playerLabel = new QLabel(player, this);
        playerLabel->setObjectName("savePlayer");
        playerLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        left->addWidget(playerLabel);
    }
    if (save.multiplayer) {
        auto* playersLabel =
                new QLabel(formatPlayers(save.connectedPlayers, save.maxPlayers), this);
        playersLabel->setObjectName("savePlayers");
        playersLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        playersLabel->setToolTip("Jugadores conectados ahora");
        left->addWidget(playersLabel);
    }
    left->addStretch(1);
    if (!date.isEmpty()) {
        auto* dateLabel = new QLabel(date, this);
        dateLabel->setObjectName("saveDate");
        dateLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        left->addWidget(dateLabel);
    }
    line->addLayout(left);

    line->addStretch(1);
    if (save.multiplayer) {
        auto* badge = new QLabel(this);
        badge->setObjectName("saveBadge");
        badge->setPixmap(assets_.saveList().coopBadge);
        badge->setFixedSize(SaveListRects::kCoopBadgeW, SaveListRects::kCoopBadgeH);
        badge->setAttribute(Qt::WA_TransparentForMouseEvents);
        badge->setAccessibleName("Cooperativa");
        badge->setToolTip("Cooperativa");
        line->addWidget(badge, 0, Qt::AlignVCenter);
        line->addStretch(1);
    }

    auto* right = new QVBoxLayout();
    right->setSpacing(SaveListRects::kRowTextGap);

    right->addStretch(1);
    auto* deleteLine = new QHBoxLayout();
    deleteLine->addStretch(1);
    auto* deleteButton =
            new TitleButton(assets_.saveList().deleteIcon, assets_.saveList().deleteIconHover,
                            "Eliminar partida", this);
    deleteButton->setObjectName("deleteSaveButton");
    deleteButton->setFixedSize(SaveListRects::kDeleteSize, SaveListRects::kDeleteSize);

    connect(deleteButton, &QAbstractButton::clicked, this, &SaveRowButton::deleteRequested);
    deleteLine->addWidget(deleteButton);
    right->addLayout(deleteLine);

    right->addStretch(1);
    auto* nameLine = new QHBoxLayout();
    nameLine->addStretch(1);
    auto* nameLabel = new QLabel(name, this);
    nameLabel->setObjectName("saveName");
    nameLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    nameLine->addWidget(nameLabel);
    right->addLayout(nameLine);

    right->addStretch(1);
    auto* statsLine = new QHBoxLayout();
    statsLine->setSpacing(SaveListRects::kRowStatsGap);
    auto* goldBox = new QHBoxLayout();
    goldBox->setSpacing(SaveListRects::kRowIconGap);
    auto* coin = new QLabel(this);
    coin->setObjectName("saveCoinIcon");
    coin->setPixmap(assets_.saveList().coinIcon);
    coin->setFixedSize(SaveListRects::kCoinW, SaveListRects::kCoinH);
    coin->setAttribute(Qt::WA_TransparentForMouseEvents);
    goldBox->addWidget(coin);
    auto* goldLabel = new QLabel(formatGold(save.gold), this);
    goldLabel->setObjectName("saveGold");
    goldLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    goldBox->addWidget(goldLabel);
    statsLine->addLayout(goldBox);
    auto* timeBox = new QHBoxLayout();
    timeBox->setSpacing(SaveListRects::kRowIconGap);
    auto* clock = new QLabel(this);
    clock->setObjectName("saveClockIcon");
    clock->setPixmap(assets_.saveList().clockIcon);
    clock->setFixedSize(SaveListRects::kClockW, SaveListRects::kClockH);
    clock->setAttribute(Qt::WA_TransparentForMouseEvents);
    timeBox->addWidget(clock);
    auto* timeLabel = new QLabel(formatPlayTime(save.playTimeSeconds), this);
    timeLabel->setObjectName("savePlayTime");
    timeLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    timeBox->addWidget(timeLabel);
    statsLine->addLayout(timeBox);
    right->addLayout(statsLine);

    line->addLayout(right);
}

void SaveRowButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (!isEnabled()) {
        painter.setOpacity(SaveListRects::kDisabledOpacity);
        painter.drawPixmap(rect(), assets_.saveList().rowBox);
        return;
    }
    if (underMouse() || hasFocus()) {
        painter.drawPixmap(rect(), assets_.saveList().rowBoxHover);
        return;
    }
    painter.drawPixmap(rect(), assets_.saveList().rowBox);
}

void SaveRowButton::enterEvent(QEnterEvent* event) {
    QAbstractButton::enterEvent(event);
    update();
}

void SaveRowButton::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    update();
}

QString SaveRowButton::formatGold(std::uint32_t gold) const {
    QString digits = QString::number(gold);
    QString grouped;
    const qsizetype separators = digits.size() / SaveListRects::kGoldGroupDigits;
    const qsizetype suffix = 1;
    grouped.reserve(digits.size() + separators + suffix);
    for (qsizetype i = 0; i < digits.size(); ++i) {
        const qsizetype remaining = digits.size() - i;
        if (i > 0 && remaining % SaveListRects::kGoldGroupDigits == 0) {
            grouped.append(QLatin1Char('.'));
        }
        grouped.append(digits.at(i));
    }
    grouped.append(QLatin1Char('o'));
    return grouped;
}

QString SaveRowButton::formatPlayTime(std::uint32_t seconds) const {
    const std::uint32_t hours = seconds / SaveListRects::kSecondsPerHour;
    const std::uint32_t minutes =
            (seconds % SaveListRects::kSecondsPerHour) / SaveListRects::kSecondsPerMinute;
    return QString("%1:%2").arg(hours).arg(minutes, SaveListRects::kMinutesWidth,
                                           SaveListRects::kDecimalBase, QLatin1Char('0'));
}

QString SaveRowButton::formatPlayers(std::uint32_t connectedPlayers,
                                     std::uint32_t maxPlayers) const {
    return QString("%1/%2 jugadores").arg(connectedPlayers).arg(maxPlayers);
}
