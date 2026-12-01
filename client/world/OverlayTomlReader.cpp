#include "world/OverlayTomlReader.h"

#include <array>
#include <string>
#include <utility>

#include "world/ConfigError.h"
#include "world/OverlayKeys.h"
#include "world/SceneKeys.h"
#include "world/SceneTomlReader.h"
#include "world/TomlKeys.h"
#include "world_model/TileCodec.h"

namespace world {

OverlayTomlReader::OverlayTomlReader(const tomlcfg::TomlDocument& doc):
        doc_(doc),
        actionsByName_{{kActionPopup, StructureAction::Popup},
                       {kActionEnterMap, StructureAction::EnterMap}} {}

WorldOverlay OverlayTomlReader::read() const {
    WorldOverlay overlay;
    readScale(overlay);

    // Las hojas propias del cliente (opcionales) las lee el lector de
    // escenas: misma sintaxis que scenes.toml.
    SceneDescription sheets;
    SceneTomlReader(doc_).readExtraTileSets(sheets);
    for (const auto& [name, def]: sheets.tilesets) {
        overlay.tilesets.emplace(name, def);
    }

    readDecorations(overlay);
    readMarkerNpcs(overlay);
    readRoles(overlay);
    readWindows(overlay);
    readMapElements(overlay);
    return overlay;
}

void OverlayTomlReader::readWindows(WorldOverlay& overlay) const {
    if (!doc_.hasKey(kKeyOverlayWindows)) {
        return;
    }
    for (const std::string& kind: doc_.subtableKeys(kKeyOverlayWindows)) {
        const std::string base = std::string(kKeyOverlayWindows) + kPathSeparator + kind;
        WindowOverlay window;
        const std::string spanPath = base + kPathSeparator + kKeySpan;
        const std::array<int, 2> span = doc_.getIntArray<2>(spanPath);
        if (span[0] <= 0 || span[1] <= 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, spanPath);
        }
        window.span = {span[0], span[1]};
        window.day = readWindowArt(base + kPathSeparator + kKeyOverlayWindowDay, overlay);
        window.night = readWindowArt(base + kPathSeparator + kKeyOverlayWindowNight, overlay);
        overlay.windows[kind] = window;
    }
}

WindowArt OverlayTomlReader::readWindowArt(const std::string& base,
                                           const WorldOverlay& overlay) const {
    const std::string tilesetPath = base + kPathSeparator + kKeyOverlayWindowTileset;
    WindowArt art;
    art.tileset = doc_.getString(tilesetPath);
    if (overlay.tilesets.count(art.tileset) == 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, tilesetPath);
    }
    const std::string atPath = base + kPathSeparator + kKeyAt;
    const std::array<int, 2> at = doc_.getIntArray<2>(atPath);
    if (at[0] < 0 || at[1] < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, atPath);
    }
    art.sheetCell = {at[0], at[1]};
    return art;
}

void OverlayTomlReader::readScale(WorldOverlay& overlay) const {
    const std::string path = std::string(kKeyOverlayWorld) + kPathSeparator + kKeyOverlayScale;
    if (!doc_.hasKey(path)) {
        return;
    }
    overlay.scale = doc_.getInt(path);
    if (overlay.scale <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, path);
    }
}

void OverlayTomlReader::readDecorations(WorldOverlay& overlay) const {
    if (!doc_.hasKey(kKeyOverlayDecorations)) {
        return;
    }
    for (const std::string& key: doc_.subtableKeys(kKeyOverlayDecorations)) {
        const std::string base = std::string(kKeyOverlayDecorations) + kPathSeparator + key;
        DecorationOverlay decoration;
        const std::string nightPath = base + kPathSeparator + kKeyOverlayNightTile;
        if (doc_.hasKey(nightPath)) {
            try {
                const std::optional<worldmodel::TileRef> tile =
                        worldmodel::TileCodec().decode(doc_.getString(nightPath), nightPath);
                if (!tile.has_value()) {
                    throw ConfigError(ConfigErrorKind::InvalidValue, nightPath);
                }
                decoration.night = NightVariant{tile->tileset, {tile->column, tile->row}};
            } catch (const worldmodel::FormatError& error) {
                throw ConfigError(error);
            }
        }
        readEnter(base, decoration);
        overlay.decorations.emplace(key, decoration);
    }
}

void OverlayTomlReader::readEnter(const std::string& base, DecorationOverlay& decoration) const {
    const std::string enterPath = base + kPathSeparator + kKeyEnter;
    if (!doc_.hasKey(enterPath)) {
        return;
    }
    const std::array<int, 2> rows = doc_.getIntArray<2>(enterPath + kPathSeparator + kKeyEnterRows);
    if (rows[0] < 0 || rows[1] < rows[0]) {
        throw ConfigError(ConfigErrorKind::InvalidValue,
                          enterPath + kPathSeparator + kKeyEnterRows);
    }
    const Direction facing = SceneTomlReader(doc_).parseFacing(
            doc_.getString(enterPath + kPathSeparator + kKeyEnterFacing), enterPath);
    const std::string markerPath = enterPath + kPathSeparator + kKeyOverlayEnterMarker;
    const std::string marker =
            doc_.hasKey(markerPath) ? doc_.getString(markerPath) : std::string(kDefaultEnterMarker);
    decoration.enter = OverlayEnter{rows[0], rows[1], facing, marker};
}

void OverlayTomlReader::readRoles(WorldOverlay& overlay) const {
    if (!doc_.hasKey(kKeyOverlayRoles)) {
        return;
    }
    for (const std::string& role: doc_.subtableKeys(kKeyOverlayRoles)) {
        const std::string base = std::string(kKeyOverlayRoles) + kPathSeparator + role;
        const std::string actionPath = base + kPathSeparator + kKeyOverlayAction;
        const auto action = actionsByName_.find(doc_.getString(actionPath));
        if (action == actionsByName_.end()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, actionPath);
        }
        const std::string targetPath = base + kPathSeparator + kKeyOverlayTarget;
        const std::string target = doc_.getString(targetPath);
        if (target.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, targetPath);
        }
        overlay.roles[role] = RoleBehavior{action->second, target};
    }
}

void OverlayTomlReader::readMarkerNpcs(WorldOverlay& overlay) const {
    if (!doc_.hasKey(kKeyOverlayMarkers)) {
        return;
    }
    for (const std::string& kind: doc_.subtableKeys(kKeyOverlayMarkers)) {
        const std::string path = std::string(kKeyOverlayMarkers) + kPathSeparator + kind +
                                 kPathSeparator + kKeyOverlayNpc;
        overlay.markerNpcs[kind] = doc_.getString(path);
    }
}

void OverlayTomlReader::readMapElements(WorldOverlay& overlay) const {
    if (!doc_.hasKey(kKeyOverlayMaps)) {
        return;
    }
    const SceneTomlReader scenes(doc_);
    for (const std::string& mapId: doc_.subtableKeys(kKeyOverlayMaps)) {
        // Los elementos se validan contra las hojas del overlay.
        SceneDescription scratch;
        scenes.readExtraTileSets(scratch);
        scenes.readExtraElements(std::string(kKeyOverlayMaps) + kPathSeparator + mapId,
                                 overlay.scale, scratch);
        overlay.mapElements[mapId] = std::move(scratch.elements);
    }
}

}  // namespace world
