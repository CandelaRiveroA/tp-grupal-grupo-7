#pragma once

#include <QAbstractButton>
#include <QString>
#include <cstdint>

class CharacterLayerSource;
class LobbyAssets;
class QPaintEvent;
class QEvent;
struct SaveSummary;

class SaveRowButton: public QAbstractButton {
    Q_OBJECT

public:
    SaveRowButton(const SaveSummary& save, int rowNumber, const CharacterLayerSource* source,
                  const LobbyAssets& assets, QWidget* parent = nullptr);

signals:
    void deleteRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QString formatGold(std::uint32_t gold) const;
    QString formatPlayTime(std::uint32_t seconds) const;
    QString formatPlayers(std::uint32_t connectedPlayers, std::uint32_t maxPlayers) const;

    const LobbyAssets& assets_;
};
