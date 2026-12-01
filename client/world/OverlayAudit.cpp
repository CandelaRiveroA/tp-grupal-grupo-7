#include "world/OverlayAudit.h"

#include <set>
#include <string>

#include "world/OverlayKeys.h"
#include "world/TomlKeys.h"
#include "world_model/WorldVocabulary.h"

namespace world {

std::vector<ConfigError> OverlayAudit::unmatched(const worldmodel::World& world,
                                                 const WorldOverlay& overlay) const {
    std::set<std::string> usedTiles;
    for (const auto& entry: world.maps) {
        for (const worldmodel::MapObject& object: entry.second.objects) {
            usedTiles.insert(object.tile.key());
        }
    }

    std::vector<ConfigError> findings;
    for (const auto& entry: overlay.decorations) {
        if (usedTiles.count(entry.first) == 0) {
            findings.emplace_back(
                    ConfigErrorKind::UnmatchedEntry,
                    std::string(kKeyOverlayDecorations) + kPathSeparator + entry.first);
        }
    }
    // Un marker del overlay que el vocabulario del editor no conoce
    // nunca va a aparecer en un mapa.
    const worldmodel::WorldVocabulary vocabulary;
    for (const auto& entry: overlay.markerNpcs) {
        if (!vocabulary.markerKindFrom(entry.first).has_value()) {
            findings.emplace_back(ConfigErrorKind::UnmatchedEntry,
                                  std::string(kKeyOverlayMarkers) + kPathSeparator + entry.first);
        }
    }
    for (const auto& entry: overlay.windows) {
        if (!vocabulary.markerKindFrom(entry.first).has_value()) {
            findings.emplace_back(ConfigErrorKind::UnmatchedEntry,
                                  std::string(kKeyOverlayWindows) + kPathSeparator + entry.first);
        }
    }
    for (const auto& entry: overlay.roles) {
        if (!vocabulary.objectRoleFrom(entry.first).has_value()) {
            findings.emplace_back(ConfigErrorKind::UnmatchedEntry,
                                  std::string(kKeyOverlayRoles) + kPathSeparator + entry.first);
        }
    }
    for (const auto& entry: overlay.mapElements) {
        if (world.maps.count(entry.first) == 0) {
            findings.emplace_back(ConfigErrorKind::UnmatchedEntry,
                                  std::string(kKeyOverlayMaps) + kPathSeparator + entry.first);
        }
    }
    return findings;
}

}  // namespace world
