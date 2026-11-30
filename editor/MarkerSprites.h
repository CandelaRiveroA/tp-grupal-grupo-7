#pragma once

#include <QPixmap>
#include <map>

#include "world_model/Marker.h"

class EditorUiConfig;

// Sprites de los marcadores visibles en paleta y lienzo del editor.
class MarkerSprites {
public:
    explicit MarkerSprites(const EditorUiConfig& uiConfig);

    const QPixmap& sprite(worldmodel::MarkerKind kind) const;

private:
    QPixmap defaultSprite_;
    std::map<worldmodel::MarkerKind, QPixmap> sprites_;
};
