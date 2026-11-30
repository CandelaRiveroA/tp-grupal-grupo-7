#include "PaletteListWidget.h"

#include <QFontMetrics>
#include <QListView>
#include <QListWidgetItem>
#include <QRect>
#include <QSize>
#include <Qt>
#include <algorithm>
#include <vector>

PaletteListWidget::PaletteListWidget(const QString& objectName,
                                     const EditorUiLayout::Palette& metrics, QWidget* parent):
        QListWidget(parent), metrics_(metrics) {
    setObjectName(objectName);
    setViewMode(QListView::IconMode);
    setMovement(QListView::Static);
    setResizeMode(QListView::Adjust);
    setWrapping(true);
    setWordWrap(true);
    setTextElideMode(Qt::ElideNone);
    setUniformItemSizes(true);
    setIconSize(QSize(metrics_.iconSize, metrics_.iconSize));
    setGridSize(QSize(metrics_.cellWidth, metrics_.minCellHeight));
    setSpacing(metrics_.itemSpacing);
}

void PaletteListWidget::setCards(const std::vector<Card>& cards) {
    clear();

    const QFontMetrics metrics = fontMetrics();
    const int textWidth = metrics_.cellWidth - metrics_.textInset;
    const int wrapFlags = Qt::AlignHCenter | Qt::TextWordWrap | Qt::TextWrapAnywhere;
    int maxLabelHeight = 0;

    for (const Card& card: cards) {
        auto* item = new QListWidgetItem(card.icon, card.label, this);
        item->setToolTip(card.label);

        const int labelHeight =
                metrics.boundingRect(QRect(0, 0, textWidth, 0), wrapFlags, card.label).height();
        maxLabelHeight = std::max(maxLabelHeight, labelHeight);
    }

    // Reserva altura uniforme suficiente para el nombre completo sin recorte.
    const int cellHeight = std::max(metrics_.minCellHeight,
                                    metrics_.iconSize + maxLabelHeight + metrics_.cellPadding);
    setGridSize(QSize(metrics_.cellWidth, cellHeight));
}
