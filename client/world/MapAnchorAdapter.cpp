#include "world/MapAnchorAdapter.h"

#include <array>
#include <string>
#include <utility>

#include "world/ArtCellFit.h"
#include "world/ConfigError.h"
#include "world/OverlayKeys.h"
#include "world/TomlKeys.h"
#include "world_model/WorldVocabulary.h"

namespace world {

MapAnchorAdapter::MapAnchorAdapter(const WorldOverlay& overlay): overlay_(overlay) {}

void MapAnchorAdapter::add(const worldmodel::Map& map, SceneDescription& scene) const {
    const worldmodel::WorldVocabulary vocabulary;
    for (const worldmodel::Marker& marker: map.markers) {
        const std::string kind = vocabulary.toText(marker.kind);
        const GridCell cell{marker.cell.column, marker.cell.row};
        scene.markers.push_back(SceneMarker{kind, cell});
        addWindow(kind, cell, scene);
        const auto npc = overlay_.markerNpcs.find(kind);
        if (npc != overlay_.markerNpcs.end()) {
            scene.npcCells[npc->second] = cell;
        }
    }
    for (const worldmodel::Portal& portal: map.portals) {
        scene.portals.push_back(ScenePortal{vocabulary.toText(portal.kind),
                                            {portal.cell.column, portal.cell.row},
                                            portal.targetMap,
                                            {portal.targetCell.column, portal.targetCell.row}});
    }
}

void MapAnchorAdapter::addWindow(const std::string& kind, const GridCell& cell,
                                 SceneDescription& scene) const {
    const auto found = overlay_.windows.find(kind);
    if (found == overlay_.windows.end()) {
        return;
    }
    const WindowOverlay& window = found->second;
    const std::string path = std::string(kKeyOverlayWindows) + kPathSeparator + kind;
    const std::array<std::pair<const WindowArt*, TimeOfDay>, 2> variants = {
            {{&window.day, TimeOfDay::Day}, {&window.night, TimeOfDay::Night}}};
    for (const auto& [art, when]: variants) {
        const auto tileset = scene.tilesets.find(art->tileset);
        if (tileset == scene.tilesets.end()) {
            throw ConfigError(ConfigErrorKind::InvalidValue,
                              path + kPathSeparator + kKeyOverlayWindowTileset);
        }
        ElementPlacement element;
        element.tileset = art->tileset;
        element.pieceSize = window.span;
        for (int row = 0; row < window.span.rows; ++row) {
            for (int column = 0; column < window.span.columns; ++column) {
                element.pieceCells.push_back(
                        {art->sheetCell.column + column, art->sheetCell.row + row});
            }
        }
        const int drawScale =
                ArtCellFit().scaleFor(tileset->second, scene.cellPixelSize, art->tileset);
        element.draw = {DrawMode::Single, drawScale, drawScale};
        element.at = cell;
        element.span = window.span;
        element.when = when;
        scene.elements.push_back(std::move(element));
    }
}

}  // namespace world
