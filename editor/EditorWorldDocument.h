#pragma once

#include <QObject>
#include <QString>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "world_model/Geometry.h"
#include "world_model/Map.h"
#include "world_model/MapObject.h"
#include "world_model/MapRules.h"
#include "world_model/Marker.h"
#include "world_model/PlacementRejection.h"
#include "world_model/Portal.h"
#include "world_model/ValidationIssue.h"
#include "world_model/World.h"
#include "world_model/WorldFactory.h"
#include "world_model/WorldValidator.h"

#include "DocumentOperation.h"
#include "EntityRef.h"

namespace worldmodel {
class PrefabCatalog;
struct PrefabDef;
struct Scenario;
class ScenarioLibrary;
class WorldRepository;
}  // namespace worldmodel

// Dueno unico del mundo en edicion, reglas, validacion y mutaciones atomicas.
class EditorWorldDocument: public QObject {
    Q_OBJECT

public:
    EditorWorldDocument(const worldmodel::ScenarioLibrary& scenarios,
                        const worldmodel::WorldRepository& worlds,
                        const worldmodel::PrefabCatalog& catalog, QObject* parent = nullptr);

    bool openWorld(const std::string& name);
    bool createDefaultWorld(const std::string& name);
    void setWorld(const worldmodel::World& world);
    void selectMap(const std::string& mapId);

    const worldmodel::World& world() const;
    const worldmodel::Map* activeMap() const;
    const std::string& activeMapId() const;
    const worldmodel::MapRules& rules() const;
    const worldmodel::ScenarioLibrary& scenarios() const;
    const worldmodel::WorldRepository& repository() const;
    bool isDirty() const;
    std::vector<const worldmodel::Scenario*> scenarioOptionsForActiveMap() const;

    std::vector<worldmodel::ValidationIssue> validate() const;
    bool saveIfValid(std::vector<worldmodel::ValidationIssue>& issues, QString& savedPath);
    bool addExtraMap(const worldmodel::Scenario& scenario, const std::string& id);
    void removeActiveExtraMap();
    bool replaceActiveScenario(const worldmodel::Scenario& scenario);

    // Mutadores de colocacion: nullopt = nada que reportar (se aplico, o no hay mapa activo /
    // entidad valida, casos que el lienzo no produce); con valor = la regla lo rechazo.
    std::optional<worldmodel::PlacementRejection> placePrefab(const worldmodel::PrefabDef& prefab,
                                                              worldmodel::TilePos cell);
    std::optional<worldmodel::PlacementRejection> placeMarker(worldmodel::MarkerKind kind,
                                                              worldmodel::TilePos cell);
    bool eraseAt(worldmodel::TilePos cell);
    std::optional<EntityRef> hitTestAt(worldmodel::TilePos cell) const;
    std::optional<std::size_t> portalAt(worldmodel::TilePos cell) const;
    std::optional<worldmodel::PlacementRejection> moveEntity(const EntityRef& target,
                                                             worldmodel::TilePos cell);
    // Indice del portal creado; nullopt solo si no entra en el mapa activo (PortalOutsideMap).
    std::optional<std::size_t> placePortal(worldmodel::PortalKind kind, worldmodel::TilePos cell,
                                           int width, int height);
    void setPortalTarget(const std::string& originMapId, std::size_t portalIndex,
                         const std::string& targetMapId, worldmodel::TilePos targetCell);
    // Puertas de edificios del mapa activo que conectan con su interior (portales implicitos).
    std::vector<worldmodel::TileRect> doorPortalAreas() const;
    // Llegadas al mapa activo: destinos de portales de cualquier mapa y la salida de interior.
    std::vector<worldmodel::TileRect> arrivalAreas() const;

signals:
    void worldReset();
    void activeMapChanged();
    void activeMapEdited();
    void mapListChanged();
    void dirtyChanged(bool dirty);
    void worldTilesetsChanged();
    void errorOccurred(DocumentOperation operation, const QString& detail);

private:
    using MoveApplier = std::optional<worldmodel::PlacementRejection> (EditorWorldDocument::*)(
            worldmodel::Map& map, std::size_t index, worldmodel::TilePos cell);
    using ErasableCheck = bool (EditorWorldDocument::*)(const worldmodel::Map& map,
                                                        std::size_t index) const;
    using EntityEraser = void (EditorWorldDocument::*)(worldmodel::Map& map, std::size_t index);

    worldmodel::Map* mutableActiveMap();
    bool runGuarded(DocumentOperation operation, const std::function<void()>& action);
    std::vector<EntityRef> entitiesAt(worldmodel::TilePos cell) const;
    bool isObjectErasable(const worldmodel::Map& map, std::size_t index) const;
    bool isMarkerErasable(const worldmodel::Map& map, std::size_t index) const;
    bool isPortalErasable(const worldmodel::Map& map, std::size_t index) const;
    void eraseObject(worldmodel::Map& map, std::size_t index);
    void eraseMarker(worldmodel::Map& map, std::size_t index);
    void erasePortal(worldmodel::Map& map, std::size_t index);
    std::optional<worldmodel::PlacementRejection> moveObject(worldmodel::Map& map,
                                                             std::size_t index,
                                                             worldmodel::TilePos cell);
    std::optional<worldmodel::PlacementRejection> moveMarker(worldmodel::Map& map,
                                                             std::size_t index,
                                                             worldmodel::TilePos cell);
    std::optional<worldmodel::PlacementRejection> movePortal(worldmodel::Map& map,
                                                             std::size_t index,
                                                             worldmodel::TilePos cell);
    std::optional<std::size_t> linkedPortalObjectIndex(const worldmodel::Map& map,
                                                       const worldmodel::Portal& portal) const;
    worldmodel::MapObject makeObjectFromPrefab(const worldmodel::PrefabDef& prefab,
                                               worldmodel::TilePos cell) const;
    void ensureWorldTileset(const std::string& tilesetId);
    void syncFarmCabins(std::optional<int> erasedCabinIndex);
    void commitActiveMapEdit(std::optional<int> erasedCabinIndex);
    void setDirty(bool dirty);

    const worldmodel::ScenarioLibrary& scenarios_;
    const worldmodel::WorldRepository& worlds_;
    const worldmodel::PrefabCatalog& catalog_;
    worldmodel::MapRules rules_;
    worldmodel::WorldFactory factory_;
    worldmodel::WorldValidator validator_;
    worldmodel::World world_;
    std::string activeMapId_;
    bool dirty_ = false;
    std::map<EntityKind, MoveApplier> moveAppliers_;
    std::map<EntityKind, ErasableCheck> erasableChecks_;
    std::map<EntityKind, EntityEraser> erasers_;
};
