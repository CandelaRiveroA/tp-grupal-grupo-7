#include "world_model/MapRules.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "world_model/PrefabCatalog.h"

namespace worldmodel {

MapRules::MapRules():
        markerSpecs_{
                {MarkerKind::Bed, MarkerSpec{2, 4, {0, -2}, true, false}},
                {MarkerKind::GeneralWindow, MarkerSpec{1, 2, {0, 0}, false, true}},
                {MarkerKind::CoopWindow, MarkerSpec{1, 1, {0, 0}, false, true}},
                {MarkerKind::SmallWindow, MarkerSpec{1, 2, {0, 0}, false, true}},
        },
        fixedPortalTargets_{
                {PortalKind::TownEntrance, kTownMapId},
                {PortalKind::FarmEntrance, kFarmMapId},
                {PortalKind::DungeonEntrance, dungeonId(1)},
                {PortalKind::DungeonExit, kFarmMapId},
        },
        portalTargetResolvers_{
                {PortalKind::TownEntrance, &MapRules::resolveFixedPortalTarget},
                {PortalKind::FarmEntrance, &MapRules::resolveFixedPortalTarget},
                {PortalKind::DungeonEntrance, &MapRules::resolveFixedPortalTarget},
                {PortalKind::DungeonExit, &MapRules::resolveFixedPortalTarget},
                {PortalKind::InteriorExit, &MapRules::resolveInteriorExitTarget},
                {PortalKind::StairsDown, &MapRules::resolveStairsDownTarget},
        } {
    const auto add = [this](const std::string& id, MapKind kind) -> MapRule& {
        rules_.push_back(MapRule{});
        MapRule& rule = rules_.back();
        rule.id = id;
        rule.kind = kind;
        return rule;
    };

    MapRule& farm = add(kFarmMapId, MapKind::Farm);
    farm.requiredObjects = {ObjectRole::Barn};
    farm.requiredPortals = {PortalKind::TownEntrance, PortalKind::DungeonEntrance};

    MapRule& town = add(kTownMapId, MapKind::Town);
    town.requiredObjects = {ObjectRole::Carpentry, ObjectRole::Blacksmith, ObjectRole::GeneralStore,
                            ObjectRole::Ranch, ObjectRole::CommunityCenter};
    town.requiredPortals = {PortalKind::FarmEntrance};

    for (int k = kMinPlayers; k <= kMaxPlayers; ++k) {
        MapRule& cabin = add(cabinId(k), MapKind::Cabin);
        cabin.allowedMarkers = {MarkerKind::Bed, MarkerKind::GeneralWindow, MarkerKind::CoopWindow,
                                MarkerKind::SmallWindow};
        cabin.requiredMarkers = {{MarkerKind::Bed, true}};
        cabin.requiredPortals = {PortalKind::InteriorExit};
        cabin.interiorObject = ObjectRole::Cabin;
        cabin.interiorExitTarget = kFarmMapId;
    }

    struct ShopRuleSpec {
        const char* id = nullptr;
        MapKind mapKind = MapKind::Carpentry;
        ObjectRole role = ObjectRole::Carpentry;
        MarkerKind merchant = MarkerKind::MerchantRobin;
    };
    const ShopRuleSpec shops[] = {
            {"carpentry", MapKind::Carpentry, ObjectRole::Carpentry, MarkerKind::MerchantRobin},
            {"blacksmith", MapKind::Blacksmith, ObjectRole::Blacksmith, MarkerKind::MerchantClint},
            {"general_store", MapKind::GeneralStore, ObjectRole::GeneralStore,
             MarkerKind::MerchantPierre},
            {"ranch", MapKind::Ranch, ObjectRole::Ranch, MarkerKind::MerchantMarnie},
    };
    for (const ShopRuleSpec& spec: shops) {
        MapRule& shop = add(spec.id, spec.mapKind);
        shop.allowedMarkers = {spec.merchant, MarkerKind::GeneralWindow, MarkerKind::CoopWindow,
                               MarkerKind::SmallWindow};
        shop.requiredMarkers = {{spec.merchant, true}};
        shop.requiredPortals = {PortalKind::InteriorExit};
        shop.interiorObject = spec.role;
        shop.interiorExitTarget = kTownMapId;
    }

    MapRule& barn = add("barn", MapKind::Barn);
    barn.allowedMarkers = {MarkerKind::GeneralWindow, MarkerKind::CoopWindow};
    barn.requiredPortals = {PortalKind::InteriorExit};
    barn.interiorObject = ObjectRole::Barn;
    barn.interiorExitTarget = kFarmMapId;

    for (int level = 1; level <= kDungeonLevels; ++level) {
        MapRule& dungeon = add(dungeonId(level), MapKind::Dungeon);
        dungeon.requiredPortals = {PortalKind::DungeonExit};
        if (level < kDungeonLevels) {
            dungeon.requiredPortals.push_back(PortalKind::StairsDown);
        }
    }
}

const std::vector<MapRule>& MapRules::all() const { return rules_; }

const MapRule* MapRules::find(const std::string& id) const {
    const auto it = std::find_if(rules_.begin(), rules_.end(),
                                 [&](const MapRule& rule) { return rule.id == id; });
    return it != rules_.end() ? &(*it) : nullptr;
}

std::vector<std::string> MapRules::requiredMapIds(int cabinCount) const {
    std::vector<std::string> ids;
    ids.reserve(rules_.size());
    for (const MapRule& rule: rules_) {
        const std::optional<int> cabin = cabinIndex(rule.id);
        if (cabin.has_value() && *cabin > cabinCount) {
            continue;
        }
        ids.push_back(rule.id);
    }
    return ids;
}

std::optional<std::string> MapRules::requiredHostMap(ObjectRole role) const {
    for (const MapRule& rule: rules_) {
        if (std::find(rule.requiredObjects.begin(), rule.requiredObjects.end(), role) !=
            rule.requiredObjects.end()) {
            return rule.id;
        }
    }
    for (const MapRule& rule: rules_) {
        if (rule.interiorObject == role && rule.interiorExitTarget.has_value()) {
            return rule.interiorExitTarget;
        }
    }
    return std::nullopt;
}

std::vector<std::string> MapRules::exteriorIds() const {
    std::vector<std::string> ids;
    for (const MapRule& rule: rules_) {
        if (!rule.interiorObject.has_value() && rule.kind != MapKind::Dungeon) {
            ids.push_back(rule.id);
        }
    }
    return ids;
}

const std::string& MapRules::homeMapId() const { return homeMapId_; }

std::vector<std::string> MapRules::fixedInteriorIds() const {
    std::vector<std::string> ids;
    for (const MapRule& rule: rules_) {
        if (rule.interiorObject.has_value() && rule.kind != MapKind::Cabin) {
            ids.push_back(rule.id);
        }
    }
    return ids;
}

bool MapRules::isInteriorHost(const std::string& mapId) const {
    return std::any_of(rules_.begin(), rules_.end(),
                       [&](const MapRule& rule) { return rule.interiorExitTarget == mapId; });
}

bool MapRules::linksInterior(const std::string& hostMapId, ObjectRole role) const {
    return std::any_of(rules_.begin(), rules_.end(), [&](const MapRule& rule) {
        return rule.interiorObject == role && rule.interiorExitTarget == hostMapId;
    });
}

// farm/town: todo es borrable, wirePortals re-enlaza salidas y el validador exige lo obligatorio.
bool MapRules::isObjectErasable(const std::string& mapId, ObjectRole role) const {
    return role == ObjectRole::Decoration || role == ObjectRole::Building || isInteriorHost(mapId);
}

bool MapRules::isValidMapId(const std::string& id) const {
    if (id.empty()) {
        return false;
    }
    return std::all_of(id.begin(), id.end(), [](char character) {
        return (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') ||
               character == '-' || character == '_';
    });
}

// El nombre es tambien el nombre de archivo (<nombre>.toml), asi que se
// rechaza lo que romperia el path.
bool MapRules::isValidWorldName(const std::string& name) const {
    return !name.empty() && name != "." && name != ".." && name.find('/') == std::string::npos &&
           name.find('\0') == std::string::npos;
}

std::string MapRules::cabinId(int k) const { return "cabin_" + std::to_string(k); }

std::optional<int> MapRules::cabinIndex(const std::string& id) const {
    for (int k = kMinPlayers; k <= kMaxPlayers; ++k) {
        if (cabinId(k) == id) {
            return k;
        }
    }
    return std::nullopt;
}

std::string MapRules::dungeonId(int level) const { return "dungeon_" + std::to_string(level); }

std::optional<int> MapRules::dungeonLevel(const std::string& id) const {
    for (int level = 1; level <= kDungeonLevels; ++level) {
        if (dungeonId(level) == id) {
            return level;
        }
    }
    return std::nullopt;
}

std::optional<std::string> MapRules::expectedPortalTarget(const std::string& mapId,
                                                          PortalKind kind) const {
    const auto it = portalTargetResolvers_.find(kind);
    if (it == portalTargetResolvers_.end()) {
        return std::nullopt;
    }
    return std::invoke(it->second, this, mapId, kind);
}

std::optional<std::string> MapRules::resolveFixedPortalTarget(const std::string& /*mapId*/,
                                                              PortalKind kind) const {
    const auto it = fixedPortalTargets_.find(kind);
    return it != fixedPortalTargets_.end() ? std::optional<std::string>(it->second) : std::nullopt;
}

std::optional<std::string> MapRules::resolveInteriorExitTarget(const std::string& mapId,
                                                               PortalKind /*kind*/) const {
    const MapRule* rule = find(mapId);
    return rule != nullptr ? rule->interiorExitTarget : std::nullopt;
}

std::optional<std::string> MapRules::resolveStairsDownTarget(const std::string& mapId,
                                                             PortalKind /*kind*/) const {
    const std::optional<int> level = dungeonLevel(mapId);
    if (level.has_value() && *level < kDungeonLevels) {
        return dungeonId(*level + 1);
    }
    return std::nullopt;
}

MarkerSpec MapRules::markerSpec(MarkerKind kind) const {
    const auto it = markerSpecs_.find(kind);
    if (it != markerSpecs_.end()) {
        return it->second;
    }
    return MarkerSpec{};
}

TilePos MapRules::markerOrigin(MarkerKind kind, TilePos cell) const {
    const MarkerSpec spec = markerSpec(kind);
    return TilePos{cell.column + spec.offset.column, cell.row + spec.offset.row};
}

TileRect MapRules::markerArea(MarkerKind kind, TilePos cell) const {
    const MarkerSpec spec = markerSpec(kind);
    return TileRect{markerOrigin(kind, cell), spec.width, spec.height};
}

bool MapRules::markerAllowedIn(const std::string& mapId, MarkerKind kind) const {
    const MapRule* rule = find(mapId);
    if (rule == nullptr) {
        return true;  // los mapas extra admiten cualquier marcador
    }
    return std::find(rule->allowedMarkers.begin(), rule->allowedMarkers.end(), kind) !=
           rule->allowedMarkers.end();
}

std::optional<PlacementRejection> MapRules::markerRejection(const Map& map, MarkerKind kind,
                                                            TilePos cell) const {
    if (!markerAllowedIn(map.id, kind)) {
        return PlacementRejection{RejectionKind::MarkerNotAllowed, kind, {}};
    }
    const MarkerSpec spec = markerSpec(kind);
    const TilePos origin = markerOrigin(kind, cell);
    // isAreaWalkable ya exige que el area entre en el mapa.
    if (spec.requiresWalkable && !map.isAreaWalkable(origin, spec.width, spec.height)) {
        return PlacementRejection{RejectionKind::MarkerNeedsWalkable, kind, {}};
    }
    if (!map.fits(origin, spec.width, spec.height)) {
        return PlacementRejection{RejectionKind::MarkerOutsideMap, kind, {}};
    }
    return std::nullopt;
}

std::optional<PlacementRejection> MapRules::prefabRejection(const Map& map, const PrefabDef& prefab,
                                                            TilePos cell) const {
    if (!map.fits(cell, prefab.width, prefab.height)) {
        return PlacementRejection{RejectionKind::ObjectOutsideMap, std::nullopt, {}};
    }
    if (!prefab.role.has_value()) {
        return std::nullopt;
    }
    const std::optional<std::string> hostMap = requiredHostMap(*prefab.role);
    if (hostMap.has_value() && map.id != *hostMap) {
        return PlacementRejection{RejectionKind::HostMapOnly, std::nullopt, *hostMap};
    }
    if (*prefab.role == ObjectRole::Cabin && map.countObjects(ObjectRole::Cabin) >= kMaxPlayers) {
        return PlacementRejection{RejectionKind::CabinLimit, std::nullopt, {}};
    }
    return std::nullopt;
}

bool MapRules::canPlaceMarker(const Map& map, MarkerKind kind, TilePos cell) const {
    return !markerRejection(map, kind, cell).has_value();
}

bool MapRules::isMarkerUnique(const std::string& mapId, MarkerKind kind) const {
    const MapRule* rule = find(mapId);
    if (rule == nullptr) {
        return false;
    }
    return std::any_of(rule->requiredMarkers.begin(), rule->requiredMarkers.end(),
                       [kind](const MarkerRule& req) { return req.kind == kind && req.unique; });
}

bool MapRules::roleRequiresDoor(ObjectRole role) const {
    return std::any_of(rules_.begin(), rules_.end(),
                       [role](const MapRule& rule) { return rule.interiorObject == role; });
}

const MapObject* MapRules::findInteriorBuilding(const Map& hostMap,
                                                const MapRule& interiorRule) const {
    if (!interiorRule.interiorObject.has_value()) {
        return nullptr;
    }
    const ObjectRole role = *interiorRule.interiorObject;
    if (role == ObjectRole::Cabin) {
        const std::optional<int> targetIndex = cabinIndex(interiorRule.id);
        if (!targetIndex.has_value()) {
            return nullptr;
        }
        int currentCabin = 0;
        const auto it = std::find_if(
                hostMap.objects.begin(), hostMap.objects.end(), [&](const MapObject& object) {
                    return object.role == ObjectRole::Cabin && ++currentCabin == *targetIndex;
                });
        return it != hostMap.objects.end() ? &(*it) : nullptr;
    }

    const MapObject* match = nullptr;
    int count = 0;
    for (const MapObject& object: hostMap.objects) {
        if (object.role == role) {
            match = &object;
            ++count;
        }
    }
    return count == 1 ? match : nullptr;
}

}  // namespace worldmodel
