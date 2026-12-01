#include "NineSliceFrame.h"

#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QtGlobal>

NineSliceFrame::NineSliceFrame(const FrameSpec& spec, QWidget* parent):
        QWidget(parent), frame_(loadFrame(spec.sprite, spec.slice)), scale_(spec.scale) {
    const QMargins& slice = spec.slice;
    setContentsMargins(slice * scale_);
    setMinimumSize((slice.left() + slice.right()) * scale_,
                   (slice.top() + slice.bottom()) * scale_);
}

NineSlice NineSliceFrame::loadFrame(const QString& resource, const QMargins& slice) {
    const QPixmap pixmap(resource);
    if (pixmap.isNull()) {
        qWarning("NineSliceFrame: %s no carga", qPrintable(resource));
    }
    return NineSlice(pixmap, slice);
}

void NineSliceFrame::paintEvent(QPaintEvent*) {
    if (cached_.isNull()) {
        rebuild();
    }
    QPainter(this).drawPixmap(0, 0, cached_);
}

void NineSliceFrame::resizeEvent(QResizeEvent*) { rebuild(); }

void NineSliceFrame::rebuild() {
    const int originalWidth = width() / scale_;
    const int originalHeight = height() / scale_;
    if (originalWidth <= 0 || originalHeight <= 0) {
        cached_ = QPixmap();
        return;
    }
    cached_ = frame_.build(originalWidth, originalHeight, scale_);
}
