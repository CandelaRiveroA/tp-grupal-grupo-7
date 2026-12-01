#include "MarkerSprites.h"

#include <QString>
#include <map>

#include "EditorUiConfig.h"

MarkerSprites::MarkerSprites(const EditorUiConfig& uiConfig):
        defaultSprite_(uiConfig.defaultMarkerSpritePath()) {
    std::map<QString, QPixmap> sheetCache;
    for (const EditorUiConfig::MarkerEntry& entry: uiConfig.markers()) {
        auto sheetIt = sheetCache.find(entry.spritePath);
        if (sheetIt == sheetCache.end()) {
            sheetIt = sheetCache.emplace(entry.spritePath, QPixmap(entry.spritePath)).first;
        }
        const QPixmap pixmap = entry.spriteRect.has_value() ?
                                       sheetIt->second.copy(*entry.spriteRect) :
                                       sheetIt->second;
        sprites_.emplace(entry.kind, pixmap);
    }
}

const QPixmap& MarkerSprites::sprite(worldmodel::MarkerKind kind) const {
    const auto it = sprites_.find(kind);
    if (it != sprites_.end()) {
        return it->second;
    }
    return defaultSprite_;
}
