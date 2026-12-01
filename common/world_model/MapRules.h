#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "world_model/Constants.h"
#include "world_model/Map.h"
#include "world_model/MapObject.h"
#include "world_model/Marker.h"
#include "world_model/PlacementRejection.h"
#include "world_model/Portal.h"

namespace worldmodel {

struct PrefabDef;

struct MarkerRule {
    MarkerKind kind = MarkerKind::Bed;
    bool unique = false;
};

struct MarkerSpec {
    int width = 1;
    int height = 1;
    TilePos offset{0, 0};  // esquina sup-izq respecto de la celda guardada
    bool requiresWalkable = true;
    bool erasable = false;
};

struct MapRule {
    std::string id;
    MapKind kind;
    std::vector<MarkerKind> allowedMarkers;
    std::vector<MarkerRule> requiredMarkers;
    std::vector<ObjectRole> requiredObjects;
    std::vector<PortalKind> requiredPortals;
    std::optional<ObjectRole> interiorObject;
    std::optional<std::string> interiorExitTarget;
};

class MapRules {
public:
    MapRules();

    const std::vector<MapRule>& all() const;
    const MapRule* find(const std::string& id) const;
    std::vector<std::string> requiredMapIds(int cabinCount) const;
    // Mapa anfitrion donde debe colocarse un objeto con `role`, si aplica.
    std::optional<std::string> requiredHostMap(ObjectRole role) const;
    // IDs de exteriores obligatorios (farm, town).
    std::vector<std::string> exteriorIds() const;
    const std::string& homeMapId() const;
    // IDs de interiores unicos (excluye cabanas por jugador).
    std::vector<std::string> fixedInteriorIds() const;
    bool isInteriorHost(const std::string& mapId) const;
    bool linksInterior(const std::string& hostMapId, ObjectRole role) const;
    bool isObjectErasable(const std::string& mapId, ObjectRole role) const;
    bool isValidMapId(const std::string& id) const;
    bool isValidWorldName(const std::string& name) const;
    std::string cabinId(int k) const;
    std::optional<int> cabinIndex(const std::string& id) const;
    std::string dungeonId(int level) const;
    std::optional<int> dungeonLevel(const std::string& id) const;
    std::optional<std::string> expectedPortalTarget(const std::string& mapId,
                                                    PortalKind kind) const;
    MarkerSpec markerSpec(MarkerKind kind) const;
    TilePos markerOrigin(MarkerKind kind, TilePos cell) const;
    TileRect markerArea(MarkerKind kind, TilePos cell) const;
    bool markerAllowedIn(const std::string& mapId, MarkerKind kind) const;
    // nullopt: la regla admite la colocacion.
    std::optional<PlacementRejection> markerRejection(const Map& map, MarkerKind kind,
                                                      TilePos cell) const;
    std::optional<PlacementRejection> prefabRejection(const Map& map, const PrefabDef& prefab,
                                                      TilePos cell) const;
    bool canPlaceMarker(const Map& map, MarkerKind kind, TilePos cell) const;
    bool isMarkerUnique(const std::string& mapId, MarkerKind kind) const;
    bool roleRequiresDoor(ObjectRole role) const;
    const MapObject* findInteriorBuilding(const Map& hostMap, const MapRule& interiorRule) const;

private:
    using PortalTargetResolver = std::optional<std::string> (MapRules::*)(const std::string& mapId,
                                                                          PortalKind kind) const;

    std::optional<std::string> resolveFixedPortalTarget(const std::string& mapId,
                                                        PortalKind kind) const;
    std::optional<std::string> resolveInteriorExitTarget(const std::string& mapId,
                                                         PortalKind kind) const;
    std::optional<std::string> resolveStairsDownTarget(const std::string& mapId,
                                                       PortalKind kind) const;

    std::vector<MapRule> rules_;
    std::string homeMapId_ = kFarmMapId;
    std::map<MarkerKind, MarkerSpec> markerSpecs_;
    std::map<PortalKind, std::string> fixedPortalTargets_;
    std::map<PortalKind, PortalTargetResolver> portalTargetResolvers_;
};

}  // namespace worldmodel
