#include "world_model/WorldValidator.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "world_model/Constants.h"

namespace worldmodel {

WorldValidator::WorldValidator():
        roleLabels_{
                {ObjectRole::Cabin, "cabana"},
                {ObjectRole::Barn, "granero"},
                {ObjectRole::Carpentry, "carpinteria de Robin"},
                {ObjectRole::Blacksmith, "herreria de Clint"},
                {ObjectRole::GeneralStore, "tienda de Pierre"},
                {ObjectRole::Ranch, "rancho de Marnie"},
                {ObjectRole::CommunityCenter, "centro comunitario"},
        },
        markerLabels_{
                {MarkerKind::Bed, "cama"},
                {MarkerKind::MerchantMarnie, "comerciante Marnie"},
                {MarkerKind::MerchantClint, "comerciante Clint"},
                {MarkerKind::MerchantPierre, "comerciante Pierre"},
                {MarkerKind::MerchantRobin, "comerciante Robin"},
                {MarkerKind::GeneralWindow, "ventana general"},
                {MarkerKind::CoopWindow, "ventana granero"},
                {MarkerKind::SmallWindow, "ventana chica"},
        },
        portalLabels_{
                {PortalKind::TownEntrance, "al pueblo (town)"},
                {PortalKind::FarmEntrance, "a la granja (farm)"},
                {PortalKind::DungeonEntrance, "a la mazmorra (dungeon_1)"},
                {PortalKind::StairsDown, "escaleras al siguiente nivel"},
                {PortalKind::DungeonExit, "salida de mazmorra (farm)"},
                {PortalKind::InteriorExit, "salida al exterior"},
        } {}

bool WorldValidator::portalAllowedIn(const std::string& mapId, PortalKind kind) const {
    if (kind == PortalKind::Link) {
        return true;
    }
    const MapRule* rule = rules_.find(mapId);
    return rule != nullptr && std::find(rule->requiredPortals.begin(), rule->requiredPortals.end(),
                                        kind) != rule->requiredPortals.end();
}

void WorldValidator::addIssue(std::vector<ValidationIssue>& issues, IssueCode code,
                              const std::string& mapId, TilePos cell,
                              const std::string& detail) const {
    issues.push_back(ValidationIssue{code, mapId, cell, detail});
}

std::vector<ValidationIssue> WorldValidator::validate(const World& world) const {
    std::vector<ValidationIssue> issues;
    checkWorld(world, issues);
    checkRequiredMaps(world, issues);
    for (const auto& entry: world.maps) {
        checkMap(world, entry.second, issues);
    }
    return issues;
}

void WorldValidator::checkWorld(const World& world, std::vector<ValidationIssue>& issues) const {
    if (world.formatVersion != kFormatVersion) {
        addIssue(issues, IssueCode::UnsupportedVersion, "");
    }
    if (world.name.empty()) {
        addIssue(issues, IssueCode::EmptyName, "");
    } else if (!rules_.isValidWorldName(world.name)) {
        addIssue(issues, IssueCode::InvalidName, "");
    }
}

void WorldValidator::checkRequiredMaps(const World& world,
                                       std::vector<ValidationIssue>& issues) const {
    const auto farmIt = world.maps.find("farm");
    const int rawCabins =
            farmIt != world.maps.end() ?
                    countItems(farmIt->second.objects, &MapObject::role, ObjectRole::Cabin) :
                    0;
    const int expectedCabins = std::min(rawCabins, kMaxPlayers);

    for (const auto& [key, map]: world.maps) {
        const std::optional<int> cabinIdx = rules_.cabinIndex(key);
        if (!rules_.isValidMapId(key) || key != map.id ||
            (cabinIdx.has_value() && *cabinIdx > expectedCabins)) {
            addIssue(issues, IssueCode::InvalidMapId, key);
        }
        const MapRule* rule = rules_.find(key);
        if (rule == nullptr) {
            if (map.kind != MapKind::Dungeon && map.level != 0) {
                addIssue(issues, IssueCode::WrongDungeonLevel, key);
            }
            continue;
        }
        if (map.kind != rule->kind) {
            addIssue(issues, IssueCode::WrongMapKind, key);
        }
        const int expectedLevel = rules_.dungeonLevel(key).value_or(0);
        if (map.level != expectedLevel) {
            addIssue(issues, IssueCode::WrongDungeonLevel, key);
        }
    }

    for (const std::string& id: rules_.requiredMapIds(expectedCabins)) {
        if (world.maps.find(id) == world.maps.end()) {
            addIssue(issues, IssueCode::MissingRequiredMap, id);
        }
    }
}

void WorldValidator::checkMap(const World& world, const Map& map,
                              std::vector<ValidationIssue>& issues) const {
    if (!map.hasValidDimensions() || map.tileSize <= 0) {
        addIssue(issues, IssueCode::InvalidDimensions, map.id);
        return;
    }

    const std::size_t cells = map.cellCount();
    const bool collisionSizesMatch =
            map.baseCollision.size() == cells && map.collision.size() == cells;
    if (map.baseCollision.size() != cells) {
        addIssue(issues, IssueCode::GridSizeMismatch, map.id);
    }
    if (map.collision.size() != cells) {
        addIssue(issues, IssueCode::GridSizeMismatch, map.id);
    }
    if (map.ground.size() != cells) {
        addIssue(issues, IssueCode::GridSizeMismatch, map.id);
    }
    if (map.paths.size() != cells) {
        addIssue(issues, IssueCode::GridSizeMismatch, map.id);
    }
    if (!map.front.empty() && map.front.size() != cells) {
        addIssue(issues, IssueCode::GridSizeMismatch, map.id);
    }
    if (collisionSizesMatch && map.collision != map.composeCollision()) {
        addIssue(issues, IssueCode::CollisionOutOfSync, map.id);
    }

    checkGridTiles(world, map, map.ground, issues);
    checkGridTiles(world, map, map.paths, issues);
    checkGridTiles(world, map, map.front, issues);

    checkObjects(world, map, issues);
    checkMarkers(map, issues);
    checkPortals(world, map, issues);
}

void WorldValidator::checkGridTiles(const World& world, const Map& map, const TileGrid& grid,
                                    std::vector<ValidationIssue>& issues) const {
    const std::size_t width = static_cast<std::size_t>(map.width);
    for (std::size_t i = 0; i < grid.size(); ++i) {
        const std::optional<TileRef>& tile = grid[i];
        if (!tile.has_value() || world.tilesets.find(tile->tileset) != world.tilesets.end()) {
            continue;
        }
        const TilePos cell{static_cast<int>(i % width), static_cast<int>(i / width)};
        addIssue(issues, IssueCode::UnknownTileset, map.id, cell);
    }
}

void WorldValidator::checkObjects(const World& world, const Map& map,
                                  std::vector<ValidationIssue>& issues) const {
    const MapRule* rule = rules_.find(map.id);
    if (rule != nullptr) {
        for (const ObjectRole role: rule->requiredObjects) {
            requireUniqueItem(map, map.objects, &MapObject::role, role, IssueCode::MissingObject,
                              IssueCode::DuplicateObject, labelFor(role, roleLabels_), issues);
        }
    }
    if (map.id == "farm") {
        const int cabins = countItems(map.objects, &MapObject::role, ObjectRole::Cabin);
        if (cabins == 0) {
            addIssue(issues, IssueCode::MissingObject, map.id, {-1, -1}, "cabana");
        } else if (cabins > kMaxPlayers) {
            addIssue(issues, IssueCode::DuplicateObject, map.id, {-1, -1}, "cabana (max 4)");
        }
    }

    for (const MapObject& object: map.objects) {
        if (rules_.roleRequiresDoor(object.role)) {
            if (!object.door.has_value()) {
                addIssue(issues, IssueCode::ObjectDoorMissing, map.id, object.cell);
            } else if (object.doorWidth <= 0 || !map.fits(*object.door, object.doorWidth, 1)) {
                addIssue(issues, IssueCode::ObjectDoorOutOfBounds, map.id, object.cell);
            } else if (!map.isAreaWalkable(*object.door, object.doorWidth, 1)) {
                addIssue(issues, IssueCode::ObjectDoorNotWalkable, map.id, object.cell);
            }
        }

        if (!map.fits(object.cell, object.width, object.height)) {
            addIssue(issues, IssueCode::ObjectOutOfBounds, map.id, object.cell);
        }

        if (world.tilesets.find(object.tile.tileset) == world.tilesets.end()) {
            addIssue(issues, IssueCode::UnknownTileset, map.id, object.cell);
        }
    }
}

void WorldValidator::checkMarkers(const Map& map, std::vector<ValidationIssue>& issues) const {
    for (const Marker& marker: map.markers) {
        const MarkerSpec spec = rules_.markerSpec(marker.kind);
        const TilePos origin = rules_.markerOrigin(marker.kind, marker.cell);
        if (!rules_.markerAllowedIn(map.id, marker.kind)) {
            addIssue(issues, IssueCode::UnexpectedMarker, map.id, marker.cell);
        }
        if (!map.fits(origin, spec.width, spec.height)) {
            addIssue(issues, IssueCode::MarkerOutOfBounds, map.id, marker.cell);
        } else if (spec.requiresWalkable && !map.isAreaWalkable(origin, spec.width, spec.height)) {
            addIssue(issues, IssueCode::MarkerNotWalkable, map.id, marker.cell);
        }
    }

    const MapRule* rule = rules_.find(map.id);
    if (rule == nullptr) {
        return;
    }
    for (const MarkerRule& required: rule->requiredMarkers) {
        const std::string label = labelFor(required.kind, markerLabels_);
        if (required.unique) {
            requireUniqueItem(map, map.markers, &Marker::kind, required.kind,
                              IssueCode::MissingMarker, IssueCode::DuplicateMarker, label, issues);
        } else if (countItems(map.markers, &Marker::kind, required.kind) == 0) {
            addIssue(issues, IssueCode::MissingMarker, map.id, {-1, -1}, label);
        }
    }
}

void WorldValidator::checkPortalArea(const Map& areaMap, TilePos origin, int width, int height,
                                     const std::string& reportMapId, TilePos reportCell,
                                     IssueCode outOfBoundsCode, IssueCode notWalkableCode,
                                     std::vector<ValidationIssue>& issues) const {
    if (width <= 0 || height <= 0 || !areaMap.fits(origin, width, height)) {
        addIssue(issues, outOfBoundsCode, reportMapId, reportCell);
        return;
    }
    if (!areaMap.isAreaWalkable(origin, width, height)) {
        addIssue(issues, notWalkableCode, reportMapId, reportCell);
    }
}

void WorldValidator::checkPortals(const World& world, const Map& map,
                                  std::vector<ValidationIssue>& issues) const {
    const MapRule* rule = rules_.find(map.id);
    for (const Portal& portal: map.portals) {
        const bool allowed = portalAllowedIn(map.id, portal.kind);
        if (!allowed) {
            addIssue(issues, IssueCode::UnexpectedPortal, map.id, portal.cell);
        }

        checkPortalArea(map, portal.cell, portal.width, portal.height, map.id, portal.cell,
                        IssueCode::PortalOutOfBounds, IssueCode::PortalNotWalkable, issues);

        const auto target = world.maps.find(portal.targetMap);
        if (target == world.maps.end()) {
            addIssue(issues, IssueCode::PortalTargetMissing, map.id, portal.cell);
            continue;
        }

        const std::optional<std::string> expected =
                allowed && portal.kind != PortalKind::Link ?
                        rules_.expectedPortalTarget(map.id, portal.kind) :
                        std::nullopt;
        if (expected.has_value() && portal.targetMap != *expected) {
            addIssue(issues, IssueCode::WrongPortalTarget, map.id, portal.cell,
                     labelFor(portal.kind, portalLabels_));
        }
        if (portal.kind == PortalKind::InteriorExit && expected.has_value() &&
            portal.targetMap == *expected && rule != nullptr) {
            const MapObject* building = rules_.findInteriorBuilding(target->second, *rule);
            if (building != nullptr && building->door.has_value() &&
                !building->hitsDoor(portal.targetCell)) {
                addIssue(issues, IssueCode::WrongPortalTarget, map.id, portal.cell,
                         "puerta de " + labelFor(*rule->interiorObject, roleLabels_));
            }
        }

        checkPortalArea(target->second, portal.targetCell, portal.width, portal.height, map.id,
                        portal.cell, IssueCode::PortalTargetOutOfBounds,
                        IssueCode::PortalTargetNotWalkable, issues);
    }

    if (rule != nullptr) {
        for (const PortalKind kind: rule->requiredPortals) {
            requireUniqueItem(map, map.portals, &Portal::kind, kind, IssueCode::MissingPortal,
                              IssueCode::DuplicatePortal, labelFor(kind, portalLabels_), issues);
        }
    }
}

}  // namespace worldmodel
