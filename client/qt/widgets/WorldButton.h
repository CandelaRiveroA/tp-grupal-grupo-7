#pragma once

#include <QAbstractButton>
#include <QString>
#include <cstdint>

#include "common/model/draft/WorldSummary.h"

class LobbyAssets;
class QEnterEvent;
class QEvent;
class QPaintEvent;

class WorldButton: public QAbstractButton {
    Q_OBJECT

public:
    WorldButton(const WorldSummary& world, std::uint32_t iconId, const LobbyAssets& assets,
                QWidget* parent = nullptr);

    const WorldSummary& world() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QString makeToolTip() const;

    WorldSummary world_;
    std::uint32_t iconId_;
    const LobbyAssets& assets_;
};
