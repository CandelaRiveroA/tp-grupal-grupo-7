#include "world_model/WorldFactory.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "world_model/Constants.h"
#include "world_model/FormatError.h"

namespace worldmodel {

World WorldFactory::makeDefault(const std::string& name, const ScenarioLibrary& library,
                                const ScenarioChoice& choice) const {
    const auto require = [&](const std::string& id) -> const Scenario& {
        const Scenario* scenario = library.find(id);
        if (!scenario) {
            throw FormatError(FormatErrorKind::InvalidValue, "scenario");
        }
        return *scenario;
    };

    World world;
    world.formatVersion = kFormatVersion;
    world.name = name;

    struct MandatorySlot {
        const char* mapId;
        const std::string ScenarioChoice::*choiceField;
    };
    const MandatorySlot fixedSlots[] = {
            {"farm", &ScenarioChoice::farm},
            {"town", &ScenarioChoice::town},
            {"carpentry", &ScenarioChoice::carpentry},
            {"blacksmith", &ScenarioChoice::blacksmith},
            {"general_store", &ScenarioChoice::generalStore},
            {"ranch", &ScenarioChoice::ranch},
            {"barn", &ScenarioChoice::barn},
    };
    for (const MandatorySlot& slot: fixedSlots) {
        addMandatoryMap(world, slot.mapId, require(choice.*(slot.choiceField)));
    }
    for (int level = 1; level <= kDungeonLevels; ++level) {
        addMandatoryMap(world, rules_.dungeonId(level), require(choice.dungeons[level - 1]));
    }
    wirePortals(world);
    return world;
}

ScenarioChoice WorldFactory::firstOfEachKind(const ScenarioLibrary& library) const {
    const auto firstId = [&](MapKind kind) -> std::string {
        const std::vector<const Scenario*> options = library.byKind(kind);
        return options.empty() ? std::string{} : options.front()->id;
    };
    ScenarioChoice choice;
    choice.farm = firstId(MapKind::Farm);
    choice.town = firstId(MapKind::Town);
    choice.cabin = firstId(MapKind::Cabin);
    choice.carpentry = firstId(MapKind::Carpentry);
    choice.blacksmith = firstId(MapKind::Blacksmith);
    choice.generalStore = firstId(MapKind::GeneralStore);
    choice.ranch = firstId(MapKind::Ranch);
    choice.barn = firstId(MapKind::Barn);
    choice.dungeons.fill(firstId(MapKind::Dungeon));
    return choice;
}

void WorldFactory::addExtraMap(World& world, const Scenario& scenario,
                               const std::string& id) const {
    if (rules_.find(id) != nullptr || !rules_.isValidMapId(id) || world.maps.contains(id)) {
        throw FormatError(FormatErrorKind::InvalidValue, "maps");
    }
    mergeTilesets(world, scenario);
    world.maps.emplace(id, copyScenario(scenario, id, scenario.kind, 0));
}

void WorldFactory::replaceMapScenario(World& world, const std::string& mapId,
                                      const Scenario& scenario) const {
    if (!world.maps.contains(mapId)) {
        throw FormatError(FormatErrorKind::InvalidValue, "maps");
    }
    // Etapa sobre una copia: si algo falla, world queda intacto.
    World staged = world;
    staged.maps.erase(mapId);
    if (rules_.find(mapId) == nullptr) {
        addExtraMap(staged, scenario, mapId);
    } else {
        addMandatoryMap(staged, mapId, scenario);
        wirePortals(staged);
    }
    world = std::move(staged);
}

void WorldFactory::removeExtraMap(World& world, const std::string& mapId) const {
    if (rules_.find(mapId) != nullptr || !world.maps.contains(mapId)) {
        throw FormatError(FormatErrorKind::InvalidValue, "maps");
    }
    world.maps.erase(mapId);
}

void WorldFactory::addCabinMap(World& world, int index, const Scenario& scenario) const {
    const std::string cabinId = rules_.cabinId(index);
    if (index < kMinPlayers || index > kMaxPlayers || world.maps.contains(cabinId)) {
        throw FormatError(FormatErrorKind::InvalidValue, "maps");
    }
    addMandatoryMap(world, cabinId, scenario);
    wirePortals(world);
}

bool WorldFactory::removeCabinMap(World& world, int index) const {
    if (index < kMinPlayers || index > kMaxPlayers) {
        return false;
    }
    bool changed = world.maps.erase(rules_.cabinId(index)) > 0;
    for (int k = index + 1; k <= kMaxPlayers; ++k) {
        auto node = world.maps.extract(rules_.cabinId(k));
        if (node.empty()) {
            continue;
        }
        node.key() = rules_.cabinId(k - 1);
        node.mapped().id = node.key();
        world.maps.insert(std::move(node));
        changed = true;
    }
    return changed;
}

bool WorldFactory::ensureCabinMaps(World& world, int cabinCount,
                                   const Scenario& cabinScenario) const {
    bool added = false;
    for (int k = kMinPlayers; k <= std::min(cabinCount, kMaxPlayers); ++k) {
        if (!world.maps.contains(rules_.cabinId(k))) {
            addCabinMap(world, k, cabinScenario);
            added = true;
        }
    }
    return added;
}

void WorldFactory::addMandatoryMap(World& world, const std::string& mapId,
                                   const Scenario& scenario) const {
    const MapRule* rule = rules_.find(mapId);
    if (rule == nullptr || scenario.kind != rule->kind) {
        throw FormatError(FormatErrorKind::InvalidValue, "scenario");
    }
    mergeTilesets(world, scenario);
    world.maps.emplace(mapId, copyScenario(scenario, mapId, rule->kind,
                                           rules_.dungeonLevel(mapId).value_or(0)));
    world.maps.at(mapId).rebuildCollision();
    placeMapPoints(world, mapId);
}

void WorldFactory::checkGridTilesets(const TileGrid& grid,
                                     const std::map<std::string, TilesetDef>& tilesets) const {
    for (const std::optional<TileRef>& tile: grid) {
        if (tile.has_value() && tilesets.find(tile->tileset) == tilesets.end()) {
            throw FormatError(FormatErrorKind::InvalidValue, "tilesets");
        }
    }
}

Map WorldFactory::copyScenario(const Scenario& scenario, const std::string& id, MapKind kind,
                               int level) const {
    Map map;
    map.id = id;
    map.kind = kind;
    map.level = level;
    map.width = scenario.width;
    map.height = scenario.height;
    map.tileSize = scenario.tileSize;
    if (!map.hasValidDimensions()) {
        throw FormatError(FormatErrorKind::InvalidValue, "scenario");
    }
    const std::size_t cells = map.cellCount();
    if (scenario.collision.size() != cells || scenario.ground.size() != cells ||
        (!scenario.front.empty() && scenario.front.size() != cells)) {
        throw FormatError(FormatErrorKind::InvalidValue, "scenario");
    }
    checkGridTilesets(scenario.ground, scenario.tilesets);
    checkGridTilesets(scenario.front, scenario.tilesets);

    map.baseCollision = scenario.collision;
    map.collision = scenario.collision;
    map.ground = scenario.ground;
    map.paths.assign(cells, std::nullopt);
    if (scenario.front.empty()) {
        map.front.assign(cells, std::nullopt);
    } else {
        map.front = scenario.front;
    }
    return map;
}

void WorldFactory::mergeTilesets(World& world, const Scenario& scenario) const {
    for (const auto& [name, tileset]: scenario.tilesets) {
        const auto found = world.tilesets.find(name);
        if (found == world.tilesets.end()) {
            world.tilesets.emplace(name, tileset);
        } else if (!(found->second == tileset)) {
            throw FormatError(FormatErrorKind::InvalidValue, "tilesets");
        }
    }
}

void WorldFactory::placeMapPoints(World& world, const std::string& mapId) const {
    const MapRule* rule = rules_.find(mapId);
    if (rule == nullptr) {
        return;
    }
    Map& map = world.maps.at(mapId);
    for (const MarkerRule& marker: rule->requiredMarkers) {
        const TilePos preferredMarker = map.kind == MapKind::Cabin ?
                                                kDefaultCabinBedCell :
                                                TilePos{map.width / 2, map.height / 2};
        addMarker(map, marker.kind, findMarkerCellNear(map, marker.kind, preferredMarker));
    }
    if (std::find(rule->requiredPortals.begin(), rule->requiredPortals.end(),
                  PortalKind::InteriorExit) != rule->requiredPortals.end()) {
        addPortal(map, PortalKind::InteriorExit,
                  findWalkableNear(map, {map.width / 2, map.height - 2}));
    }
}

std::optional<TilePos> WorldFactory::findNearestCell(const Map& map, TilePos preferred,
                                                     std::optional<MarkerKind> markerKind) const {
    const auto isAcceptable = [&](TilePos pos) {
        return markerKind.has_value() ? rules_.canPlaceMarker(map, *markerKind, pos) :
                                        (map.contains(pos) && map.isWalkable(pos));
    };
    if (isAcceptable(preferred)) {
        return preferred;
    }
    int bestDist = std::numeric_limits<int>::max();
    std::optional<TilePos> best;
    for (int row = 0; row < map.height; ++row) {
        for (int col = 0; col < map.width; ++col) {
            const TilePos candidate{col, row};
            if (!isAcceptable(candidate)) {
                continue;
            }
            const int dist = std::abs(col - preferred.column) + std::abs(row - preferred.row);
            if (dist < bestDist) {
                bestDist = dist;
                best = candidate;
            }
        }
    }
    return best;
}

TilePos WorldFactory::findWalkableNear(const Map& map, TilePos preferred) const {
    const std::optional<TilePos> found = findNearestCell(map, preferred, std::nullopt);
    if (found.has_value()) {
        return *found;
    }
    return map.contains(preferred) ? preferred : TilePos{0, 0};
}

TilePos WorldFactory::findMarkerCellNear(const Map& map, MarkerKind kind, TilePos preferred) const {
    const std::optional<TilePos> found = findNearestCell(map, preferred, kind);
    return found.has_value() ? *found : findWalkableNear(map, preferred);
}

void WorldFactory::addMarker(Map& map, MarkerKind kind, TilePos cell) const {
    map.markers.push_back(Marker{kind, cell});
}

void WorldFactory::addPortal(Map& map, PortalKind kind, TilePos cell) const {
    map.portals.push_back(Portal{kind, cell, "", TilePos{}});
}

void WorldFactory::wirePortals(World& world) const {
    const auto setTarget = [&](const std::string& mapId, PortalKind kind,
                               const std::string& targetId, std::optional<TilePos> targetCell) {
        const auto mapIt = world.maps.find(mapId);
        if (mapIt == world.maps.end()) {
            return;
        }
        const auto portalIt =
                std::find_if(mapIt->second.portals.begin(), mapIt->second.portals.end(),
                             [kind](const Portal& portal) { return portal.kind == kind; });
        if (portalIt == mapIt->second.portals.end()) {
            return;
        }
        if (targetCell.has_value()) {
            portalIt->targetMap = targetId;
            portalIt->targetCell = *targetCell;
        } else {
            portalIt->targetMap.clear();
            portalIt->targetCell = TilePos{};
        }
    };

    for (const MapRule& rule: rules_.all()) {
        if (!rule.interiorObject.has_value() || !rule.interiorExitTarget.has_value() ||
            !world.maps.contains(rule.id)) {
            continue;
        }
        const auto hostIt = world.maps.find(*rule.interiorExitTarget);
        const MapObject* building = hostIt != world.maps.end() ?
                                            rules_.findInteriorBuilding(hostIt->second, rule) :
                                            nullptr;
        const std::optional<TilePos> target = building != nullptr ? building->door : std::nullopt;
        setTarget(rule.id, PortalKind::InteriorExit, *rule.interiorExitTarget, target);
    }
}

}  // namespace worldmodel
