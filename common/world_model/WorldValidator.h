#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "world_model/MapRules.h"
#include "world_model/ValidationIssue.h"
#include "world_model/World.h"

namespace worldmodel {

class WorldValidator {
public:
    WorldValidator();

    std::vector<ValidationIssue> validate(const World& world) const;

private:
    template <typename Item, typename Field>
    static int countItems(const std::vector<Item>& items, Field Item::*field, Field value) {
        return static_cast<int>(std::count_if(items.begin(), items.end(), [&](const Item& item) {
            return item.*field == value;
        }));
    }

    template <typename Enum>
    static std::string labelFor(Enum value, const std::map<Enum, std::string>& labels) {
        const auto it = labels.find(value);
        return it != labels.end() ? it->second : std::string();
    }

    template <typename Item, typename Field>
    void requireUniqueItem(const Map& map, const std::vector<Item>& items, Field Item::*field,
                           Field value, IssueCode missingCode, IssueCode duplicateCode,
                           const std::string& label, std::vector<ValidationIssue>& issues) const {
        const int count = countItems(items, field, value);
        if (count == 0) {
            addIssue(issues, missingCode, map.id, {-1, -1}, label);
        } else if (count > 1) {
            addIssue(issues, duplicateCode, map.id, {-1, -1}, label);
        }
    }

    bool portalAllowedIn(const std::string& mapId, PortalKind kind) const;
    void addIssue(std::vector<ValidationIssue>& issues, IssueCode code, const std::string& mapId,
                  TilePos cell = {-1, -1}, const std::string& detail = "") const;

    void checkWorld(const World& world, std::vector<ValidationIssue>& issues) const;
    void checkRequiredMaps(const World& world, std::vector<ValidationIssue>& issues) const;
    void checkMap(const World& world, const Map& map, std::vector<ValidationIssue>& issues) const;
    void checkGridTiles(const World& world, const Map& map, const TileGrid& grid,
                        std::vector<ValidationIssue>& issues) const;
    void checkObjects(const World& world, const Map& map,
                      std::vector<ValidationIssue>& issues) const;
    void checkMarkers(const Map& map, std::vector<ValidationIssue>& issues) const;
    void checkPortals(const World& world, const Map& map,
                      std::vector<ValidationIssue>& issues) const;
    void checkPortalArea(const Map& areaMap, TilePos origin, int width, int height,
                         const std::string& reportMapId, TilePos reportCell,
                         IssueCode outOfBoundsCode, IssueCode notWalkableCode,
                         std::vector<ValidationIssue>& issues) const;

    MapRules rules_;
    std::map<ObjectRole, std::string> roleLabels_;
    std::map<MarkerKind, std::string> markerLabels_;
    std::map<PortalKind, std::string> portalLabels_;
};

}  // namespace worldmodel
