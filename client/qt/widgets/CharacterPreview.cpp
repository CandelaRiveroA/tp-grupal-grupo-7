#include "CharacterPreview.h"

#include <QImage>
#include <QPainter>
#include <algorithm>
#include <map>

#include "qt/services/CharacterLayerSource.h"
#include "qt/theme/CharacterSheetRects.h"

CharacterPreview::CharacterPreview(const CharacterLayerSource* source, QWidget* parent):
        QWidget(parent),
        source_(source),
        layers_(),
        appearance_(),
        tints_({{CharacterLayer::Hair, CharacterLayer::HairColor},
                {CharacterLayer::Pants, CharacterLayer::PantsColor}}),
        background_(),
        composed_() {
    setObjectName("characterPreview");
    refresh();
}

void CharacterPreview::setAppearance(const CharacterAppearance& appearance) {
    appearance_ = appearance;
    refresh();
}

void CharacterPreview::setBackground(const QPixmap& background) {
    background_ = background;
    update();
}

QSize CharacterPreview::sizeHint() const {
    if (source_ == nullptr) {
        return QSize(CharacterSheetRects::kCanvasW, CharacterSheetRects::kCanvasH) *
               CharacterSheetRects::kPreviewHintScale;
    }
    return source_->canvasSize() * CharacterSheetRects::kPreviewHintScale;
}

void CharacterPreview::refresh() {
    if (source_ == nullptr) {
        composed_ = QPixmap();
        update();
        return;
    }

    const QSize canvasSize = source_->canvasSize();
    if (canvasSize.isEmpty()) {
        composed_ = QPixmap();
        update();
        return;
    }

    QPixmap assembled(canvasSize);
    assembled.fill(Qt::transparent);
    QPainter painter(&assembled);

    for (int layer = 0; layer < static_cast<int>(CharacterLayer::Count); ++layer) {
        const auto current = static_cast<CharacterLayer>(layer);
        if (!isTintLayer(current)) {
            drawLayer(painter, current);
        }
    }
    painter.end();

    composed_ = assembled;
    update();
}

bool CharacterPreview::isTintLayer(CharacterLayer layer) const {
    return std::any_of(tints_.begin(), tints_.end(),
                       [layer](const auto& entry) { return entry.second == layer; });
}

void CharacterPreview::drawLayer(QPainter& painter, CharacterLayer layer) const {
    const QPixmap image = source_->pixmap(layer, layers_.value(appearance_, layer));
    const auto tint = tints_.find(layer);
    if (tint == tints_.end()) {
        painter.drawPixmap(0, 0, image);
        return;
    }
    const CharacterLayer colorLayer = tint->second;
    const QColor color = source_->tintColor(colorLayer, layers_.value(appearance_, colorLayer));
    painter.drawPixmap(0, 0, tinted(image, color));
}

// Multiplica cada pixel por el tinte: conserva el sombreado y el alfa.
QPixmap CharacterPreview::tinted(const QPixmap& sprite, const QColor& color) const {
    if (sprite.isNull() || !color.isValid()) {
        return sprite;
    }

    QImage image = sprite.toImage().convertToFormat(QImage::Format_ARGB32);
    const int rMul = color.red();
    const int gMul = color.green();
    const int bMul = color.blue();
    for (int y = 0; y < image.height(); ++y) {
        auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = row[x];
            const int alpha = qAlpha(pixel);
            if (alpha == 0) {
                continue;
            }
            row[x] = qRgba(qRed(pixel) * rMul / 255, qGreen(pixel) * gMul / 255,
                           qBlue(pixel) * bMul / 255, alpha);
        }
    }
    return QPixmap::fromImage(image);
}

void CharacterPreview::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    // Sin background el preview queda transparente: uso la casilla del
    // contenedor en vez de pintar un relleno propio.
    if (!background_.isNull()) {
        painter.drawPixmap(rect(), background_);
    }

    if (composed_.isNull() || width() <= 0 || height() <= 0) {
        return;
    }

    const QSize canvas = composed_.size();
    const int scale = std::max(1, std::min(width() / canvas.width(), height() / canvas.height()));
    const QSize target(canvas.width() * scale, canvas.height() * scale);
    const QPoint origin((width() - target.width()) / 2, (height() - target.height()) / 2);

    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.drawPixmap(QRect(origin, target), composed_);
}
