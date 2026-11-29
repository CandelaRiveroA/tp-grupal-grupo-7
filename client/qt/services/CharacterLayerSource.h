#pragma once

#include <QColor>
#include <QObject>
#include <QPixmap>
#include <QSize>
#include <cstdint>

#include "qt/util/CharacterLayer.h"

// Fuente de las capas del personaje: cuántas variantes hay por capa, el pixmap
// de las capas dibujables y el color de tinte de las capas de color.
class CharacterLayerSource: public QObject {
    Q_OBJECT

public:
    explicit CharacterLayerSource(QObject* parent = nullptr);
    ~CharacterLayerSource() override;

    virtual QSize canvasSize() const = 0;
    virtual std::uint8_t count(CharacterLayer layer) const = 0;
    virtual QPixmap pixmap(CharacterLayer layer, std::uint8_t index) const = 0;
    virtual QColor tintColor(CharacterLayer layer, std::uint8_t index) const = 0;
};
