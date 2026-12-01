#pragma once

#include <string>

#include "world_model/Marker.h"
#include "world_model/Portal.h"

#include "ComboPalettePanel.h"

class EditorUiConfig;
class MarkerSprites;
class TilesetCache;

namespace worldmodel {
class PrefabCatalog;
struct PrefabDef;
}  // namespace worldmodel

// Panel de prefabs y marcadores con selector de categoria.
class PaletteView: public ComboPalettePanel {
    Q_OBJECT
public:
    PaletteView(const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                const MarkerSprites& markerSprites, const EditorUiConfig& uiConfig,
                QWidget* parent = nullptr);

signals:
    void prefabSelected(const worldmodel::PrefabDef* prefab);
    void markerSelected(worldmodel::MarkerKind kind);
    void portalPicked(worldmodel::PortalKind kind, int width, int height);

private:
    void populateCategory(const std::string& category);
    PaletteListWidget::Card prefabCard(const worldmodel::PrefabDef& prefab);

    const worldmodel::PrefabCatalog& catalog_;
    const TilesetCache& tilesets_;
    const MarkerSprites& markerSprites_;
    const EditorUiConfig& uiConfig_;
};
