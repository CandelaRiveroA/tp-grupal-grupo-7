#pragma once

#include <QObject>
#include <QPixmap>
#include <QSize>
#include <cstdint>

#include "common/model/draft/CharacterAppearance.h"
#include "qt/util/CharacterLayer.h"

// Fuente de las capas del personaje: cuántas variantes hay por capa y cómo se
// ve cada capa dibujable para una apariencia (ya teñida si corresponde).
class CharacterLayerSource: public QObject {
    Q_OBJECT

public:
    explicit CharacterLayerSource(QObject* parent = nullptr);
    ~CharacterLayerSource() override;

    virtual QSize canvasSize() const = 0;
    virtual std::uint8_t count(CharacterLayer layer) const = 0;
    // Pixmap del tamaño del lienzo; nulo si la capa no se dibuja (los tintes).
    virtual QPixmap layerPixmap(CharacterLayer layer,
                                const CharacterAppearance& appearance) const = 0;
};
