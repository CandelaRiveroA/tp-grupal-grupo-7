#include "PaletteView.h"

#include <QComboBox>
#include <QString>
#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include "world_model/PrefabCatalog.h"

#include "EditorUiConfig.h"
#include "MarkerSprites.h"
#include "PaletteListWidget.h"
#include "TilesetCache.h"

PaletteView::PaletteView(const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                         const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig,
                         QWidget* parent):
        ComboPalettePanel("paletteList", uiConfig, parent),
        catalog_(catalog),
        tilesets_(tilesets),
        markerSprites_(markerSprites),
        uiConfig_(uiConfig) {
    // Conectado antes de cargar: el primer addItem selecciona el indice 0 y puebla la grilla.
    connect(combo(), &QComboBox::currentIndexChanged, this, [this](int index) {
        populateCategory(combo()->itemData(index).toString().toStdString());
    });
    for (const auto& [category, label]: catalog_.categories()) {
        combo()->addItem(QString::fromStdString(label), QString::fromStdString(category));
    }
}

void PaletteView::populateCategory(const std::string& category) {
    const int iconSize = uiConfig_.layout().palette.iconSize;
    const std::vector<const worldmodel::PrefabDef*> prefabs = catalog_.byCategory(category);
    std::vector<PaletteListWidget::Card> cards;
    std::transform(prefabs.begin(), prefabs.end(), std::back_inserter(cards),
                   [this](const worldmodel::PrefabDef* prefab) { return prefabCard(*prefab); });
    for (const EditorUiConfig::MarkerEntry& entry: uiConfig_.markers()) {
        if (entry.category != category) {
            continue;
        }
        const worldmodel::MarkerKind kind = entry.kind;
        cards.push_back({
                tilesets_.centeredIcon(markerSprites_.sprite(kind), iconSize),
                entry.label,
                [this, kind] { emit markerSelected(kind); },
        });
    }
    setCards(cards);
}

PaletteListWidget::Card PaletteView::prefabCard(const worldmodel::PrefabDef& prefab) {
    const worldmodel::PrefabDef* target = &prefab;
    std::function<void()> onPick = [this, target] { emit prefabSelected(target); };
    if (prefab.portalKind.has_value()) {
        onPick = [this, target] {
            emit portalPicked(*target->portalKind, target->width, target->height);
        };
    }
    return {
            tilesets_.centeredIcon(tilesets_.prefabPixmap(prefab),
                                   uiConfig_.layout().palette.iconSize),
            QString::fromStdString(prefab.name),
            onPick,
    };
}
