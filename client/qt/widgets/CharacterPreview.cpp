#include "CharacterPreview.h"

#include <QPainter>
#include <algorithm>

#include "qt/services/CharacterLayerSource.h"
#include "qt/theme/CharacterSheetRects.h"
#include "qt/util/CharacterLayer.h"

CharacterPreview::CharacterPreview(const CharacterLayerSource& source, QWidget* parent):
        QWidget(parent), source_(source), appearance_(), background_(), composed_() {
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
    return source_.canvasSize() * CharacterSheetRects::kPreviewHintScale;
}

void CharacterPreview::refresh() {
    const QSize canvasSize = source_.canvasSize();
    if (canvasSize.isEmpty()) {
        composed_ = QPixmap();
        update();
        return;
    }

    QPixmap assembled(canvasSize);
    assembled.fill(Qt::transparent);
    QPainter painter(&assembled);
    for (int layer = 0; layer < static_cast<int>(CharacterLayer::Count); ++layer) {
        const QPixmap image = source_.layerPixmap(static_cast<CharacterLayer>(layer), appearance_);
        if (!image.isNull()) {
            painter.drawPixmap(0, 0, image);
        }
    }
    painter.end();

    composed_ = assembled;
    update();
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
