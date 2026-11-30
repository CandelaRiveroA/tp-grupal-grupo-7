#pragma once

#include <QAbstractButton>
#include <QString>
#include <cstdint>

#include "common/model/draft/WorldSummary.h"

class LobbyAssets;
class QPaintEvent;

// Mundo elegible: icono, hover y marco de seleccionado. WA_Hover repinta
// solo al entrar y salir el mouse.
class WorldButton: public QAbstractButton {
    Q_OBJECT

public:
    WorldButton(const WorldSummary& world, std::uint32_t iconId, const LobbyAssets& assets,
                QWidget* parent = nullptr);

    const WorldSummary& world() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString makeToolTip() const;

    WorldSummary world_;
    std::uint32_t iconId_;
    const LobbyAssets& assets_;
};
