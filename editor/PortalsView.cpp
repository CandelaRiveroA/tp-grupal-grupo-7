#include "PortalsView.h"

#include <QComboBox>
#include <QPainter>
#include <QString>
#include <cstddef>
#include <vector>

#include "world_model/PrefabCatalog.h"

#include "EditorUiConfig.h"
#include "PaletteListWidget.h"
#include "TilesetCache.h"

PortalsView::PortalsView(const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                         const EditorUiConfig& uiConfig, QWidget* parent):
        ComboPalettePanel("portalList", uiConfig, parent),
        catalog_(catalog),
        tilesets_(tilesets),
        uiConfig_(uiConfig),
        rune_(uiConfig.portalSpritePath()) {
    // Conectado antes de cargar: el primer addItem selecciona el indice 0 y puebla la grilla
    // (EditorUiConfigReader garantiza al menos un tamano).
    connect(combo(), &QComboBox::currentIndexChanged, this, [this](int) { populatePortals(); });
    for (const auto& opt: uiConfig_.portalSizes()) {
        combo()->addItem(opt.label);
    }
}

QIcon PortalsView::portalPreviewIcon(int width, int height) const {
    const EditorUiLayout::Palette& metrics = uiConfig_.layout().palette;
    const int cellPx = metrics.portalPreviewCellPx;
    const int blockW = width * cellPx;
    const int blockH = height * cellPx;
    QPixmap pix(blockW, blockH);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    for (int r = 0; r < height; ++r) {
        for (int c = 0; c < width; ++c) {
            p.drawPixmap(c * cellPx, r * cellPx, rune_);
        }
    }
    p.setBrush(Qt::NoBrush);
    p.drawRect(0, 0, blockW - 1, blockH - 1);
    return tilesets_.centeredIcon(pix, metrics.iconSize);
}

void PortalsView::populatePortals() {
    const EditorUiConfig::PortalSizeOption& opt =
            uiConfig_.portalSizes().at(static_cast<std::size_t>(combo()->currentIndex()));
    const QIcon defaultIcon = portalPreviewIcon(opt.width, opt.height);

    std::vector<PaletteListWidget::Card> cards;
    cards.reserve(uiConfig_.portals().size());
    for (const auto& entry: uiConfig_.portals()) {
        const worldmodel::PrefabDef* prefab = catalog_.findByPortalKind(entry.kind);
        const QIcon icon = prefab != nullptr ?
                                   tilesets_.centeredIcon(tilesets_.prefabPixmap(*prefab),
                                                          uiConfig_.layout().palette.iconSize) :
                                   defaultIcon;
        const int w = prefab != nullptr ? prefab->width : opt.width;
        const int h = prefab != nullptr ? prefab->height : opt.height;
        const worldmodel::PortalKind kind = entry.kind;
        cards.push_back({
                icon,
                QString("%1\n%2x%3").arg(entry.label).arg(w).arg(h),
                [this, kind, w, h] { emit portalPicked(kind, w, h); },
        });
    }
    setCards(cards);
}
