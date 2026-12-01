#include "SaveRowButton.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

#include "common/model/draft/SaveSummary.h"
#include "qt/theme/LobbyAssets.h"
#include "qt/theme/SaveListRects.h"
#include "qt/widgets/CharacterPreview.h"

SaveRowButton::SaveRowButton(const SaveSummary& save, int rowNumber,
                             const CharacterLayerSource& source, const LobbyAssets& assets,
                             QWidget* parent):
        TitleButton(assets.saveList().rowBox, assets.saveList().rowBoxHover,
                    QString::fromStdString(save.gameName), parent) {
    const QString name = QString::fromStdString(save.gameName);
    const QString player =
            save.players.empty() ? QString() : QString::fromStdString(save.players.front().name);
    const QString date = QString::fromStdString(save.inGameDate);

    setObjectName("saveRow");
    setFixedSize(SaveListRects::kRowW, SaveListRects::kRowH);

    auto* line = new QHBoxLayout(this);
    line->setContentsMargins(SaveListRects::kRowMarginLeft, SaveListRects::kRowMarginTop,
                             SaveListRects::kRowMarginRight, SaveListRects::kRowMarginBottom);
    line->setSpacing(SaveListRects::kRowSpacing);

    QLabel* index = addLabel(line, QString("%1.").arg(rowNumber), "saveIndex");
    line->setAlignment(index, Qt::AlignTop);

    auto* portrait = new CharacterPreview(source, this);
    portrait->setAttribute(Qt::WA_TransparentForMouseEvents);
    portrait->setAppearance(save.players.empty() ? CharacterAppearance{} :
                                                   save.players.front().appearance);
    portrait->setFixedSize(SaveListRects::kPortraitW, SaveListRects::kPortraitH);
    line->addWidget(portrait, 0, Qt::AlignVCenter);

    auto* left = new QVBoxLayout();
    left->setSpacing(SaveListRects::kRowTextGap);
    if (!player.isEmpty()) {
        addLabel(left, player, "savePlayer");
    }
    if (save.multiplayer) {
        addLabel(left, formatPlayers(save.connectedPlayers, save.maxPlayers), "savePlayers")
                ->setToolTip("Jugadores conectados ahora");
    }
    left->addStretch(1);
    if (!date.isEmpty()) {
        addLabel(left, date, "saveDate");
    }
    line->addLayout(left);

    line->addStretch(1);
    if (save.multiplayer) {
        QLabel* badge = addIcon(line, assets.saveList().coopBadge, SaveListRects::kCoopBadgeW,
                                SaveListRects::kCoopBadgeH, "saveBadge");
        line->setAlignment(badge, Qt::AlignVCenter);
        badge->setAccessibleName("Cooperativa");
        badge->setToolTip("Cooperativa");
        line->addStretch(1);
    }

    auto* right = new QVBoxLayout();
    right->setSpacing(SaveListRects::kRowTextGap);

    right->addStretch(1);
    auto* deleteLine = new QHBoxLayout();
    deleteLine->addStretch(1);
    auto* deleteButton =
            new TitleButton(assets.saveList().deleteIcon, assets.saveList().deleteIconHover,
                            "Eliminar partida", this);
    deleteButton->setObjectName("deleteSaveButton");
    deleteButton->setFixedSize(SaveListRects::kDeleteSize, SaveListRects::kDeleteSize);
    connect(deleteButton, &QAbstractButton::clicked, this, &SaveRowButton::deleteRequested);
    deleteLine->addWidget(deleteButton);
    right->addLayout(deleteLine);

    right->addStretch(1);
    auto* nameLine = new QHBoxLayout();
    nameLine->addStretch(1);
    addLabel(nameLine, name, "saveName");
    right->addLayout(nameLine);

    right->addStretch(1);
    auto* statsLine = new QHBoxLayout();
    statsLine->setSpacing(SaveListRects::kRowStatsGap);
    auto* goldBox = new QHBoxLayout();
    goldBox->setSpacing(SaveListRects::kRowIconGap);
    addIcon(goldBox, assets.saveList().coinIcon, SaveListRects::kCoinW, SaveListRects::kCoinH,
            "saveCoinIcon");
    addLabel(goldBox, formatGold(save.gold), "saveGold");
    statsLine->addLayout(goldBox);
    auto* timeBox = new QHBoxLayout();
    timeBox->setSpacing(SaveListRects::kRowIconGap);
    addIcon(timeBox, assets.saveList().clockIcon, SaveListRects::kClockW, SaveListRects::kClockH,
            "saveClockIcon");
    addLabel(timeBox, formatPlayTime(save.playTimeSeconds), "savePlayTime");
    statsLine->addLayout(timeBox);
    right->addLayout(statsLine);

    line->addLayout(right);
}

QLabel* SaveRowButton::addLabel(QBoxLayout* layout, const QString& text, const char* objectName) {
    auto* label = new QLabel(text, this);
    label->setObjectName(objectName);
    label->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(label);
    return label;
}

QLabel* SaveRowButton::addIcon(QBoxLayout* layout, const QPixmap& pixmap, int width, int height,
                               const char* objectName) {
    QLabel* icon = addLabel(layout, QString(), objectName);
    icon->setPixmap(pixmap);
    icon->setFixedSize(width, height);
    return icon;
}

// "404316" -> "404.316o": puntos cada tres cifras desde la derecha.
QString SaveRowButton::formatGold(std::uint32_t gold) const {
    QString digits = QString::number(gold);
    for (qsizetype at = digits.size() - 3; at > 0; at -= 3) {
        digits.insert(at, QLatin1Char('.'));
    }
    return digits + QLatin1Char('o');
}

// "54:40": horas sin relleno y minutos a dos cifras.
QString SaveRowButton::formatPlayTime(std::uint32_t seconds) const {
    const std::uint32_t hours = seconds / 3600;
    const std::uint32_t minutes = (seconds % 3600) / 60;
    return QString("%1:%2").arg(hours).arg(minutes, 2, 10, QLatin1Char('0'));
}

QString SaveRowButton::formatPlayers(std::uint32_t connectedPlayers,
                                     std::uint32_t maxPlayers) const {
    return QString("%1/%2 jugadores").arg(connectedPlayers).arg(maxPlayers);
}
