#pragma once

#include <QColor>
#include <QPixmap>
#include <QWidget>
#include <map>

#include "common/model/draft/CharacterAppearance.h"
#include "qt/util/CharacterLayer.h"
#include "qt/util/CharacterLayers.h"

class CharacterLayerSource;
class QPaintEvent;

// Dibuja el personaje apilando las capas que entrega el CharacterLayerSource sobre un
// lienzo vertical cacheado en composed_.
class CharacterPreview: public QWidget {
    Q_OBJECT

public:
    explicit CharacterPreview(const CharacterLayerSource* source, QWidget* parent = nullptr);

    void setAppearance(const CharacterAppearance& appearance);
    void setBackground(const QPixmap& background);

    QSize sizeHint() const override;

private:
    const CharacterLayerSource* source_;
    CharacterLayers layers_;
    CharacterAppearance appearance_;
    std::map<CharacterLayer, CharacterLayer> tints_;
    QPixmap background_;
    QPixmap composed_;

    void refresh();
    bool isTintLayer(CharacterLayer layer) const;
    void drawLayer(QPainter& painter, CharacterLayer layer) const;
    QPixmap tinted(const QPixmap& sprite, const QColor& color) const;
    void paintEvent(QPaintEvent* event) override;
};
