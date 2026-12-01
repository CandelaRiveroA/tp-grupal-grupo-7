#include "world_model/WorldTomlReader.h"

#include <cstddef>
#include <optional>
#include <string>

#include "world_model/FormatError.h"

namespace worldmodel {

WorldTomlReader::WorldTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc), fields_(doc) {}

World WorldTomlReader::read() const {
    World world;
    world.formatVersion = fields_.readFormatVersion();
    readWorld(world);
    world.tilesets = fields_.readTilesets("tilesets");
    for (const std::string& id: doc_.subtableKeys("maps")) {
        world.maps.emplace(id, readMap(world, id));
    }
    return world;
}

void WorldTomlReader::readWorld(World& world) const { world.name = doc_.getString("world.name"); }

Map WorldTomlReader::readMap(const World& world, const std::string& id) const {
    const std::string path = fields_.join("maps", id);
    Map map;
    map.id = id;

    const std::string kindPath = fields_.join(path, "kind");
    const std::optional<MapKind> kind = vocabulary_.mapKindFrom(doc_.getString(kindPath));
    if (!kind.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, kindPath);
    }
    map.kind = *kind;

    if (map.kind == MapKind::Dungeon) {
        const std::string levelPath = fields_.join(path, "level");
        map.level = doc_.getInt(levelPath);
        // El rango 1..10 depende del id y lo valida WorldValidator.
        if (map.level < 0) {
            throw FormatError(FormatErrorKind::InvalidValue, levelPath);
        }
    }

    map.width = fields_.readPositiveInt(fields_.join(path, "width"));
    map.height = fields_.readPositiveInt(fields_.join(path, "height"));
    map.tileSize = fields_.readPositiveInt(fields_.join(path, "tile_size"));

    map.baseCollision =
            fields_.readBoolGrid(fields_.join(path, "base_collision"), map.width, map.height);
    map.collision = fields_.readBoolGrid(fields_.join(path, "collision"), map.width, map.height);

    map.ground =
            fields_.readGrid(fields_.join(path, "ground"), map.width, map.height, world.tilesets);
    map.paths = fields_.readOptionalGrid(fields_.join(path, "paths"), map.width, map.height,
                                         world.tilesets);
    map.front = fields_.readOptionalGrid(fields_.join(path, "front"), map.width, map.height,
                                         world.tilesets);

    if (doc_.hasKey(fields_.join(path, "objects"))) {
        readObjects(world, path, map);
    }
    if (doc_.hasKey(fields_.join(path, "markers"))) {
        readMarkers(path, map);
    }
    if (doc_.hasKey(fields_.join(path, "portals"))) {
        readPortals(path, map);
    }
    return map;
}

void WorldTomlReader::readObjects(const World& world, const std::string& mapPath, Map& map) const {
    const std::string objectsPath = fields_.join(mapPath, "objects");
    const std::size_t count = doc_.arraySize(objectsPath);
    map.objects.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        map.objects.push_back(readObject(world, fields_.idx(objectsPath, i)));
    }
}

MapObject WorldTomlReader::readObject(const World& world, const std::string& path) const {
    MapObject object;

    const std::string rolePath = fields_.join(path, "role");
    const std::optional<ObjectRole> role = vocabulary_.objectRoleFrom(doc_.getString(rolePath));
    if (!role.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, rolePath);
    }
    object.role = *role;

    object.tile = fields_.readTileRef(fields_.join(path, "tile"), world.tilesets);
    object.cell = fields_.readTilePos(fields_.join(path, "cell"));

    const std::string sizePath = fields_.join(path, "size");
    if (doc_.hasKey(sizePath)) {
        const auto [width, height] = fields_.readPositiveSize(sizePath);
        object.width = width;
        object.height = height;
    }

    const std::string blockedPath = fields_.join(path, "blocked");
    if (doc_.hasKey(blockedPath)) {
        object.blocked = doc_.getBool(blockedPath);
    }

    const std::string doorPath = fields_.join(path, "door");
    if (doc_.hasKey(doorPath)) {
        object.door = fields_.readTilePos(doorPath);
        const std::string doorWidthPath = fields_.join(path, "door_width");
        if (doc_.hasKey(doorWidthPath)) {
            object.doorWidth = fields_.readPositiveInt(doorWidthPath);
        }
    }

    const std::string collisionGridPath = fields_.join(path, "collision_grid");
    if (doc_.hasKey(collisionGridPath)) {
        object.collisionGrid = fields_.readBoolGrid(collisionGridPath, object.width, object.height);
    }

    return object;
}

void WorldTomlReader::readMarkers(const std::string& mapPath, Map& map) const {
    const std::string markersPath = fields_.join(mapPath, "markers");
    const std::size_t count = doc_.arraySize(markersPath);
    map.markers.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        map.markers.push_back(readMarker(fields_.idx(markersPath, i)));
    }
}

Marker WorldTomlReader::readMarker(const std::string& path) const {
    Marker marker;
    const std::string kindPath = fields_.join(path, "kind");
    const std::optional<MarkerKind> kind = vocabulary_.markerKindFrom(doc_.getString(kindPath));
    if (!kind.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, kindPath);
    }
    marker.kind = *kind;
    marker.cell = fields_.readTilePos(fields_.join(path, "cell"));
    return marker;
}

void WorldTomlReader::readPortals(const std::string& mapPath, Map& map) const {
    const std::string portalsPath = fields_.join(mapPath, "portals");
    const std::size_t count = doc_.arraySize(portalsPath);
    map.portals.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        map.portals.push_back(readPortal(fields_.idx(portalsPath, i)));
    }
}

Portal WorldTomlReader::readPortal(const std::string& path) const {
    Portal portal;

    const std::string kindPath = fields_.join(path, "kind");
    const std::optional<PortalKind> kind = vocabulary_.portalKindFrom(doc_.getString(kindPath));
    if (!kind.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, kindPath);
    }
    portal.kind = *kind;

    const std::string targetMapPath = fields_.join(path, "target_map");
    portal.targetMap = doc_.getString(targetMapPath);
    if (portal.targetMap.empty()) {
        throw FormatError(FormatErrorKind::InvalidValue, targetMapPath);
    }

    portal.cell = fields_.readTilePos(fields_.join(path, "cell"));
    portal.targetCell = fields_.readTilePos(fields_.join(path, "target_cell"));

    const std::string sizePath = fields_.join(path, "size");
    if (doc_.hasKey(sizePath)) {
        const auto [width, height] = fields_.readPositiveSize(sizePath);
        portal.width = width;
        portal.height = height;
    }

    return portal;
}

}  // namespace worldmodel
