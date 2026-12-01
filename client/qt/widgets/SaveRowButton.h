#pragma once

#include <QString>
#include <cstdint>

#include "qt_theme/TitleButton.h"

class CharacterLayerSource;
class LobbyAssets;
class QBoxLayout;
class QLabel;
class QPixmap;
struct SaveSummary;

// Ranura de una partida guardada: la caja es el botón (normal, hover,
// deshabilitado como TitleButton) y adentro van los datos de la partida.
class SaveRowButton: public TitleButton {
    Q_OBJECT

public:
    SaveRowButton(const SaveSummary& save, int rowNumber, const CharacterLayerSource& source,
                  const LobbyAssets& assets, QWidget* parent = nullptr);

signals:
    void deleteRequested();

private:
    // Las etiquetas e íconos no atrapan el mouse: el click es de la ranura.
    QLabel* addLabel(QBoxLayout* layout, const QString& text, const char* objectName);
    QLabel* addIcon(QBoxLayout* layout, const QPixmap& pixmap, int width, int height,
                    const char* objectName);
    QString formatGold(std::uint32_t gold) const;
    QString formatPlayTime(std::uint32_t seconds) const;
    QString formatPlayers(std::uint32_t connectedPlayers, std::uint32_t maxPlayers) const;
};
