#pragma once

#include <QIcon>
#include <QPixmap>

#include "world_model/Portal.h"

#include "ComboPalettePanel.h"

class EditorUiConfig;
class TilesetCache;

namespace worldmodel {
class PrefabCatalog;
}

// Panel lateral para elegir un tipo de portal y su tamano de celdas.
class PortalsView: public ComboPalettePanel {
    Q_OBJECT

public:
    PortalsView(const worldmodel::PrefabCatalog& catalog, const TilesetCache& tilesets,
                const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

signals:
    void portalPicked(worldmodel::PortalKind kind, int width, int height);

private:
    void populatePortals();
    QIcon portalPreviewIcon(int width, int height) const;

    const worldmodel::PrefabCatalog& catalog_;
    const TilesetCache& tilesets_;
    const EditorUiConfig& uiConfig_;
    QPixmap rune_;
};
