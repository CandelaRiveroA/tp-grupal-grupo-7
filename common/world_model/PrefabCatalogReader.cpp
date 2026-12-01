#include "world_model/PrefabCatalogReader.h"

#include <map>
#include <optional>
#include <string>
#include <unordered_set>

#include "world_model/FormatError.h"

namespace worldmodel {

PrefabCatalogReader::PrefabCatalogReader(const tomlcfg::TomlDocument& doc):
        doc_(doc), fields_(doc) {}

PrefabCatalog PrefabCatalogReader::read() const {
    fields_.readFormatVersion();

    PrefabCatalog catalog;
    catalog.setTilesets(fields_.readTilesets("tilesets"));
    if (!doc_.hasKey("prefabs")) {
        return catalog;
    }

    const std::size_t count = doc_.arraySize("prefabs");
    catalog.reserve(count);
    std::unordered_set<std::string> seenIds;
    for (std::size_t i = 0; i < count; ++i) {
        catalog.add(readPrefab(i, catalog.tilesets(), seenIds));
    }
    return catalog;
}

std::string PrefabCatalogReader::readNonEmptyString(const std::string& path) const {
    std::string value = doc_.getString(path);
    if (value.empty()) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    return value;
}

PrefabDef PrefabCatalogReader::readPrefab(std::size_t index,
                                          const std::map<std::string, TilesetDef>& tilesets,
                                          std::unordered_set<std::string>& seenIds) const {
    const std::string path = fields_.idx("prefabs", index);
    PrefabDef prefab;

    const std::string idPath = fields_.join(path, "id");
    prefab.id = readNonEmptyString(idPath);
    if (!seenIds.insert(prefab.id).second) {
        throw FormatError(FormatErrorKind::InvalidValue, idPath);
    }

    prefab.name = readNonEmptyString(fields_.join(path, "name"));
    prefab.category = readNonEmptyString(fields_.join(path, "category"));
    prefab.categoryLabel = readNonEmptyString(fields_.join(path, "category_label"));

    prefab.tile = fields_.readTileRef(fields_.join(path, "tile"), tilesets);

    const auto [width, height] = fields_.readPositiveSize(fields_.join(path, "size"));
    prefab.width = width;
    prefab.height = height;

    const std::string rolePath = fields_.join(path, "role");
    if (doc_.hasKey(rolePath)) {
        const std::optional<ObjectRole> role = vocabulary_.objectRoleFrom(doc_.getString(rolePath));
        if (!role.has_value() || *role == ObjectRole::Decoration) {
            throw FormatError(FormatErrorKind::InvalidValue, rolePath);
        }
        prefab.role = *role;
    }

    const std::string portalKindPath = fields_.join(path, "portal_kind");
    if (doc_.hasKey(portalKindPath)) {
        const std::optional<PortalKind> portalKind =
                vocabulary_.portalKindFrom(doc_.getString(portalKindPath));
        if (!portalKind.has_value()) {
            throw FormatError(FormatErrorKind::InvalidValue, portalKindPath);
        }
        prefab.portalKind = *portalKind;
    }

    const std::string doorPath = fields_.join(path, "door");
    if (doc_.hasKey(doorPath)) {
        const TilePos door = fields_.readTilePos(doorPath);
        if (door.column < 0 || door.column >= prefab.width || door.row < 0 ||
            door.row > prefab.height) {
            throw FormatError(FormatErrorKind::InvalidValue, doorPath);
        }
        prefab.door = door;
        const std::string doorWidthPath = fields_.join(path, "door_width");
        if (doc_.hasKey(doorWidthPath)) {
            const int doorWidth = fields_.readPositiveInt(doorWidthPath);
            if (door.column + doorWidth > prefab.width) {
                throw FormatError(FormatErrorKind::InvalidValue, doorWidthPath);
            }
            prefab.doorWidth = doorWidth;
        }
    }

    prefab.collisionGrid =
            fields_.readBoolGrid(fields_.join(path, "collision_grid"), prefab.width, prefab.height);
    return prefab;
}

}  // namespace worldmodel
