#include "EditorWorldDocument.h"

#include <algorithm>
#include <exception>
#include <functional>
#include <iterator>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "world_model/Constants.h"
#include "world_model/PrefabCatalog.h"
#include "world_model/Scenario.h"
#include "world_model/ScenarioLibrary.h"
#include "world_model/WorldRepository.h"

EditorWorldDocument::EditorWorldDocument(const worldmodel::ScenarioLibrary& scenarios,
                                         const worldmodel::WorldRepository& worlds,
                                         const worldmodel::PrefabCatalog& catalog, QObject* parent):
        QObject(parent),
        scenarios_(scenarios),
        worlds_(worlds),
        catalog_(catalog),
        moveAppliers_{
                {EntityKind::Object, &EditorWorldDocument::moveObject},
                {EntityKind::Marker, &EditorWorldDocument::moveMarker},
                {EntityKind::Portal, &EditorWorldDocument::movePortal},
        },
        erasableChecks_{
                {EntityKind::Object, &EditorWorldDocument::isObjectErasable},
                {EntityKind::Marker, &EditorWorldDocument::isMarkerErasable},
                {EntityKind::Portal, &EditorWorldDocument::isPortalErasable},
        },
        erasers_{
                {EntityKind::Object, &EditorWorldDocument::eraseObject},
                {EntityKind::Marker, &EditorWorldDocument::eraseMarker},
                {EntityKind::Portal, &EditorWorldDocument::erasePortal},
        } {}

bool EditorWorldDocument::runGuarded(DocumentOperation operation,
                                     const std::function<void()>& action) {
    try {
        action();
        return true;
    } catch (const std::exception& error) {
        emit errorOccurred(operation, QString::fromStdString(error.what()));
        return false;
    }
}

bool EditorWorldDocument::openWorld(const std::string& name) {
    return runGuarded(DocumentOperation::OpenWorld, [&] { setWorld(worlds_.load(name)); });
}

bool EditorWorldDocument::createDefaultWorld(const std::string& name) {
    return runGuarded(DocumentOperation::CreateWorld, [&] {
        setWorld(factory_.makeDefault(name, scenarios_, factory_.firstOfEachKind(scenarios_)));
    });
}

void EditorWorldDocument::setWorld(const worldmodel::World& newWorld) {
    world_ = newWorld;
    activeMapId_ = rules_.homeMapId();
    setDirty(false);
    emit worldReset();
    emit mapListChanged();
    emit worldTilesetsChanged();
    emit activeMapChanged();
}

void EditorWorldDocument::selectMap(const std::string& mapId) {
    if (activeMapId_ == mapId) {
        return;
    }
    activeMapId_ = mapId;
    emit activeMapChanged();
}

const worldmodel::World& EditorWorldDocument::world() const { return world_; }

const worldmodel::Map* EditorWorldDocument::activeMap() const {
    const auto it = world_.maps.find(activeMapId_);
    return it != world_.maps.end() ? &it->second : nullptr;
}

worldmodel::Map* EditorWorldDocument::mutableActiveMap() {
    const auto it = world_.maps.find(activeMapId_);
    return it != world_.maps.end() ? &it->second : nullptr;
}

const std::string& EditorWorldDocument::activeMapId() const { return activeMapId_; }

const worldmodel::MapRules& EditorWorldDocument::rules() const { return rules_; }

const worldmodel::ScenarioLibrary& EditorWorldDocument::scenarios() const { return scenarios_; }

const worldmodel::WorldRepository& EditorWorldDocument::repository() const { return worlds_; }

bool EditorWorldDocument::isDirty() const { return dirty_; }

std::vector<const worldmodel::Scenario*> EditorWorldDocument::scenarioOptionsForActiveMap() const {
    if (rules_.find(activeMapId_) != nullptr && world_.maps.contains(activeMapId_)) {
        return scenarios_.byKind(world_.maps.at(activeMapId_).kind);
    }
    const auto& allScenarios = scenarios_.all();
    std::vector<const worldmodel::Scenario*> all;
    all.reserve(allScenarios.size());
    std::transform(allScenarios.begin(), allScenarios.end(), std::back_inserter(all),
                   [](const worldmodel::Scenario& entry) { return &entry; });
    return all;
}

std::vector<worldmodel::ValidationIssue> EditorWorldDocument::validate() const {
    return validator_.validate(world_);
}

bool EditorWorldDocument::saveIfValid(std::vector<worldmodel::ValidationIssue>& issues,
                                      QString& savedPath) {
    if (!runGuarded(DocumentOperation::Save, [&] { issues = worlds_.saveIfValid(world_); }) ||
        !issues.empty()) {
        return false;
    }
    setDirty(false);
    savedPath = QString::fromStdString(worlds_.filePathFor(world_.name));
    return true;
}

bool EditorWorldDocument::addExtraMap(const worldmodel::Scenario& scenario, const std::string& id) {
    if (!runGuarded(DocumentOperation::AddMap,
                    [&] { factory_.addExtraMap(world_, scenario, id); })) {
        return false;
    }
    activeMapId_ = id;
    setDirty(true);
    emit worldTilesetsChanged();
    emit mapListChanged();
    emit activeMapChanged();
    return true;
}

void EditorWorldDocument::removeActiveExtraMap() {
    factory_.removeExtraMap(world_, activeMapId_);
    activeMapId_ = rules_.homeMapId();
    setDirty(true);
    emit mapListChanged();
    emit activeMapChanged();
}

bool EditorWorldDocument::replaceActiveScenario(const worldmodel::Scenario& scenario) {
    if (!runGuarded(DocumentOperation::ReplaceScenario,
                    [&] { factory_.replaceMapScenario(world_, activeMapId_, scenario); })) {
        return false;
    }
    setDirty(true);
    emit worldTilesetsChanged();
    emit activeMapChanged();
    return true;
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::placePrefab(
        const worldmodel::PrefabDef& prefab, worldmodel::TilePos cell) {
    worldmodel::Map* map = mutableActiveMap();
    if (map == nullptr) {
        return std::nullopt;
    }
    if (auto rejection = rules_.prefabRejection(*map, prefab, cell)) {
        return rejection;
    }
    map->objects.push_back(makeObjectFromPrefab(prefab, cell));
    ensureWorldTileset(prefab.tile.tileset);
    commitActiveMapEdit(std::nullopt);
    return std::nullopt;
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::placeMarker(
        worldmodel::MarkerKind kind, worldmodel::TilePos cell) {
    worldmodel::Map* map = mutableActiveMap();
    if (map == nullptr) {
        return std::nullopt;
    }
    if (auto rejection = rules_.markerRejection(*map, kind, cell)) {
        return rejection;
    }
    const auto existing =
            std::find_if(map->markers.begin(), map->markers.end(),
                         [kind](const worldmodel::Marker& marker) { return marker.kind == kind; });
    if (rules_.isMarkerUnique(map->id, kind) && existing != map->markers.end()) {
        existing->cell = cell;
    } else {
        map->markers.push_back({kind, cell});
    }
    commitActiveMapEdit(std::nullopt);
    return std::nullopt;
}

std::vector<EntityRef> EditorWorldDocument::entitiesAt(worldmodel::TilePos cell) const {
    std::vector<EntityRef> hits;
    const worldmodel::Map* map = activeMap();
    if (map == nullptr) {
        return hits;
    }
    for (std::size_t i = map->markers.size(); i-- > 0;) {
        const auto& marker = map->markers[i];
        if (rules_.markerArea(marker.kind, marker.cell).contains(cell)) {
            hits.push_back({EntityKind::Marker, i});
        }
    }
    for (std::size_t i = map->portals.size(); i-- > 0;) {
        if (map->portals[i].footprint().contains(cell)) {
            hits.push_back({EntityKind::Portal, i});
        }
    }
    for (std::size_t i = map->objects.size(); i-- > 0;) {
        if (map->objects[i].footprint().contains(cell)) {
            hits.push_back({EntityKind::Object, i});
        }
    }
    return hits;
}

std::optional<EntityRef> EditorWorldDocument::hitTestAt(worldmodel::TilePos cell) const {
    const std::vector<EntityRef> hits = entitiesAt(cell);
    return hits.empty() ? std::nullopt : std::optional<EntityRef>(hits.front());
}

std::optional<std::size_t> EditorWorldDocument::portalAt(worldmodel::TilePos cell) const {
    const std::vector<EntityRef> hits = entitiesAt(cell);
    const auto it = std::find_if(hits.begin(), hits.end(), [](const EntityRef& hit) {
        return hit.kind == EntityKind::Portal;
    });
    return it != hits.end() ? std::optional<std::size_t>(it->index) : std::nullopt;
}

bool EditorWorldDocument::eraseAt(worldmodel::TilePos cell) {
    worldmodel::Map* map = mutableActiveMap();
    if (map == nullptr) {
        return false;
    }
    const std::vector<EntityRef> hits = entitiesAt(cell);
    const auto it = std::find_if(hits.begin(), hits.end(), [this, map](const EntityRef& hit) {
        return std::invoke(erasableChecks_.at(hit.kind), this, *map, hit.index);
    });
    if (it == hits.end()) {
        return false;
    }
    std::invoke(erasers_.at(it->kind), this, *map, it->index);
    return true;
}

bool EditorWorldDocument::isMarkerErasable(const worldmodel::Map& map, std::size_t index) const {
    return rules_.markerSpec(map.markers[index].kind).erasable;
}

bool EditorWorldDocument::isPortalErasable(const worldmodel::Map& map, std::size_t index) const {
    return map.portals[index].kind != worldmodel::PortalKind::InteriorExit;
}

bool EditorWorldDocument::isObjectErasable(const worldmodel::Map& map, std::size_t index) const {
    return rules_.isObjectErasable(map.id, map.objects[index].role);
}

void EditorWorldDocument::eraseMarker(worldmodel::Map& map, std::size_t index) {
    map.markers.erase(map.markers.begin() + static_cast<std::ptrdiff_t>(index));
    commitActiveMapEdit(std::nullopt);
}

void EditorWorldDocument::erasePortal(worldmodel::Map& map, std::size_t index) {
    const auto it = map.portals.begin() + static_cast<std::ptrdiff_t>(index);
    const auto linkedIdx = linkedPortalObjectIndex(map, *it);
    map.portals.erase(it);
    if (linkedIdx.has_value()) {
        map.objects.erase(map.objects.begin() + static_cast<std::ptrdiff_t>(*linkedIdx));
    }
    commitActiveMapEdit(std::nullopt);
}

void EditorWorldDocument::eraseObject(worldmodel::Map& map, std::size_t index) {
    const auto it = map.objects.begin() + static_cast<std::ptrdiff_t>(index);
    std::optional<int> erasedCabinIndex;
    if (it->role == worldmodel::ObjectRole::Cabin) {
        erasedCabinIndex = 1 + map.countObjectsBefore(worldmodel::ObjectRole::Cabin, index);
    }
    map.objects.erase(it);
    commitActiveMapEdit(erasedCabinIndex);
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::moveEntity(
        const EntityRef& target, worldmodel::TilePos cell) {
    worldmodel::Map* map = mutableActiveMap();
    const auto it = moveAppliers_.find(target.kind);
    if (map == nullptr || it == moveAppliers_.end()) {
        return std::nullopt;
    }
    return std::invoke(it->second, this, *map, target.index, cell);
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::moveObject(
        worldmodel::Map& map, std::size_t index, worldmodel::TilePos cell) {
    if (index >= map.objects.size()) {
        return std::nullopt;
    }
    auto& obj = map.objects[index];
    if (!map.fits(cell, obj.width, obj.height)) {
        return worldmodel::PlacementRejection{
                worldmodel::RejectionKind::ObjectOutsideMap, std::nullopt, {}};
    }
    const int dCol = cell.column - obj.cell.column;
    const int dRow = cell.row - obj.cell.row;
    obj.cell = cell;
    if (obj.door.has_value()) {
        obj.door->column += dCol;
        obj.door->row += dRow;
    }
    commitActiveMapEdit(std::nullopt);
    return std::nullopt;
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::moveMarker(
        worldmodel::Map& map, std::size_t index, worldmodel::TilePos cell) {
    if (index >= map.markers.size()) {
        return std::nullopt;
    }
    if (auto rejection = rules_.markerRejection(map, map.markers[index].kind, cell)) {
        return rejection;
    }
    map.markers[index].cell = cell;
    commitActiveMapEdit(std::nullopt);
    return std::nullopt;
}

std::optional<worldmodel::PlacementRejection> EditorWorldDocument::movePortal(
        worldmodel::Map& map, std::size_t index, worldmodel::TilePos cell) {
    if (index >= map.portals.size()) {
        return std::nullopt;
    }
    auto& portal = map.portals[index];
    if (!map.fits(cell, portal.width, portal.height)) {
        return worldmodel::PlacementRejection{
                worldmodel::RejectionKind::PortalOutsideMap, std::nullopt, {}};
    }
    const auto linkedIdx = linkedPortalObjectIndex(map, portal);
    portal.cell = cell;
    if (linkedIdx.has_value()) {
        map.objects[*linkedIdx].cell = cell;
    }
    commitActiveMapEdit(std::nullopt);
    return std::nullopt;
}

std::optional<std::size_t> EditorWorldDocument::placePortal(worldmodel::PortalKind kind,
                                                            worldmodel::TilePos cell, int width,
                                                            int height) {
    worldmodel::Map* map = mutableActiveMap();
    if (map == nullptr || !map->fits(cell, width, height)) {
        return std::nullopt;
    }
    if (const worldmodel::PrefabDef* prefab = catalog_.findByPortalKind(kind)) {
        map->objects.push_back(makeObjectFromPrefab(*prefab, cell));
        ensureWorldTileset(prefab->tile.tileset);
    }
    map->portals.push_back(worldmodel::Portal{kind, cell, "", {}, width, height});
    const std::size_t index = map->portals.size() - 1;
    commitActiveMapEdit(std::nullopt);
    return index;
}

void EditorWorldDocument::setPortalTarget(const std::string& originMapId, std::size_t portalIndex,
                                          const std::string& targetMapId,
                                          worldmodel::TilePos targetCell) {
    if (!world_.maps.contains(originMapId)) {
        return;
    }
    auto& portals = world_.maps.at(originMapId).portals;
    if (portalIndex >= portals.size()) {
        return;
    }
    portals[portalIndex].targetMap = targetMapId;
    portals[portalIndex].targetCell = targetCell;
    setDirty(true);
}

std::vector<worldmodel::TileRect> EditorWorldDocument::doorPortalAreas() const {
    std::vector<worldmodel::TileRect> areas;
    const worldmodel::Map* map = activeMap();
    if (map == nullptr || !rules_.isInteriorHost(map->id)) {
        return areas;
    }
    for (const auto& obj: map->objects) {
        if (obj.door.has_value() && rules_.linksInterior(map->id, obj.role)) {
            areas.push_back({*obj.door, obj.doorWidth > 0 ? obj.doorWidth : 1, 1});
        }
    }
    return areas;
}

std::vector<worldmodel::TileRect> EditorWorldDocument::arrivalAreas() const {
    std::vector<worldmodel::TileRect> areas;
    const worldmodel::Map* map = activeMap();
    if (map == nullptr) {
        return areas;
    }
    for (const worldmodel::Map& source: std::views::values(world_.maps)) {
        for (const auto& portal: source.portals) {
            if (portal.targetMap == map->id && map->contains(portal.targetCell)) {
                areas.push_back({portal.targetCell, portal.width, portal.height});
            }
        }
    }
    const worldmodel::MapRule* rule = rules_.find(map->id);
    if (rule == nullptr || !rule->interiorObject.has_value()) {
        return areas;
    }
    // Un interior tiene una unica salida (no se puede borrar): ahi se llega desde la puerta.
    const auto exit = std::find_if(map->portals.begin(), map->portals.end(),
                                   [](const worldmodel::Portal& portal) {
                                       return portal.kind == worldmodel::PortalKind::InteriorExit;
                                   });
    if (exit != map->portals.end()) {
        areas.push_back({exit->cell, 1, 1});
    }
    return areas;
}

std::optional<std::size_t> EditorWorldDocument::linkedPortalObjectIndex(
        const worldmodel::Map& map, const worldmodel::Portal& portal) const {
    const worldmodel::PrefabDef* prefab = catalog_.findByPortalKind(portal.kind);
    if (prefab == nullptr) {
        return std::nullopt;
    }
    for (std::size_t i = map.objects.size(); i-- > 0;) {
        const auto& obj = map.objects[i];
        if (obj.role == worldmodel::ObjectRole::Decoration && obj.cell == portal.cell &&
            obj.tile == prefab->tile) {
            return i;
        }
    }
    return std::nullopt;
}

worldmodel::MapObject EditorWorldDocument::makeObjectFromPrefab(const worldmodel::PrefabDef& prefab,
                                                                worldmodel::TilePos cell) const {
    const worldmodel::ObjectRole role = prefab.role.value_or(worldmodel::ObjectRole::Decoration);
    std::optional<worldmodel::TilePos> door;
    if (rules_.roleRequiresDoor(role) && prefab.door.has_value()) {
        door = worldmodel::TilePos{cell.column + prefab.door->column, cell.row + prefab.door->row};
    }
    const bool anyBlocked = std::any_of(prefab.collisionGrid.begin(), prefab.collisionGrid.end(),
                                        [](bool b) { return b; });
    return worldmodel::MapObject{
            role,         prefab.tile,          cell,
            prefab.width, prefab.height,        anyBlocked,
            door,         prefab.collisionGrid, door.has_value() ? prefab.doorWidth : 1,
    };
}

void EditorWorldDocument::ensureWorldTileset(const std::string& tilesetId) {
    const auto catIt = catalog_.tilesets().find(tilesetId);
    if (catIt != catalog_.tilesets().end()) {
        world_.tilesets.insert_or_assign(tilesetId, catIt->second);
    }
}

void EditorWorldDocument::syncFarmCabins(std::optional<int> erasedCabinIndex) {
    const bool removed =
            erasedCabinIndex.has_value() && factory_.removeCabinMap(world_, *erasedCabinIndex);
    const int cabinCount =
            world_.maps.at(rules_.homeMapId()).countObjects(worldmodel::ObjectRole::Cabin);
    const auto cabinScenarios = scenarios_.byKind(worldmodel::MapKind::Cabin);
    const bool added = !cabinScenarios.empty() &&
                       factory_.ensureCabinMaps(world_, cabinCount, *cabinScenarios.front());
    if (added) {
        emit worldTilesetsChanged();
    }
    if (removed || added) {
        emit mapListChanged();
    }
}

void EditorWorldDocument::commitActiveMapEdit(std::optional<int> erasedCabinIndex) {
    worldmodel::Map* map = mutableActiveMap();
    if (map == nullptr) {
        return;
    }
    map->rebuildCollision();
    if (activeMapId_ == rules_.homeMapId()) {
        syncFarmCabins(erasedCabinIndex);
    }
    if (rules_.isInteriorHost(activeMapId_)) {
        factory_.wirePortals(world_);
    }
    setDirty(true);
    emit activeMapEdited();
}

void EditorWorldDocument::setDirty(bool dirty) {
    if (dirty_ == dirty) {
        return;
    }
    dirty_ = dirty;
    emit dirtyChanged(dirty_);
}
