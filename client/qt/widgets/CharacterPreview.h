#pragma once

#include <QPixmap>
#include <QWidget>

#include "common/model/draft/CharacterAppearance.h"

class CharacterLayerSource;
class QPaintEvent;

// Dibuja el personaje apilando las capas que entrega el CharacterLayerSource sobre un
// lienzo vertical cacheado en composed_.
class CharacterPreview: public QWidget {
    Q_OBJECT

public:
    explicit CharacterPreview(const CharacterLayerSource& source, QWidget* parent = nullptr);

    void setAppearance(const CharacterAppearance& appearance);
    void setBackground(const QPixmap& background);

    QSize sizeHint() const override;

private:
    const CharacterLayerSource& source_;
    CharacterAppearance appearance_;
    QPixmap background_;
    QPixmap composed_;

    void refresh();
    void paintEvent(QPaintEvent* event) override;
};
