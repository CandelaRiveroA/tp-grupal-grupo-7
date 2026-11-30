#include "MinimapGenerator.h"

#include <QPainter>
#include <QString>

#include "world_model/World.h"
#include "world_model/WorldRepository.h"

#include "EditorConstants.h"
#include "TilesetCache.h"
#include "WorldPainter.h"

MinimapGenerator::MinimapGenerator():
        minimapKinds_{worldmodel::MapKind::Farm, worldmodel::MapKind::Town} {}

QImage MinimapGenerator::renderMap(const worldmodel::Map& map, const TilesetCache& tilesets) {
    if (!map.hasValidDimensions() || map.tileSize <= 0) {
        return QImage();
    }
    const int px = editor::kMinimapPxPerCell;
    QImage image(map.width * px, map.height * px, QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return QImage();
    }
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const double scale = static_cast<double>(px) / map.tileSize;
    painter.scale(scale, scale);
    WorldPainter().paintWorldLayers(&painter, map, tilesets);
    return image;
}

std::optional<QStringList> MinimapGenerator::generate(
        const worldmodel::World& world, const TilesetCache& tilesets,
        const worldmodel::WorldRepository& worlds) const {
    if (!worlds.prepareMinimapsDir(world)) {
        return std::nullopt;
    }
    QStringList failedMaps;
    for (const auto& [mapId, map]: world.maps) {
        if (!minimapKinds_.contains(map.kind)) {
            continue;
        }
        const QImage image = renderMap(map, tilesets);
        const QString path = QString::fromStdString(worlds.minimapPathFor(world.name, mapId));
        if (image.isNull() || !image.save(path, "PNG")) {
            failedMaps << QString::fromStdString(mapId);
        }
    }
    return failedMaps;
}
