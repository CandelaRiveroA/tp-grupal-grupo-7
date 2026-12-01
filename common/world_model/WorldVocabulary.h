#pragma once

#include <map>
#include <optional>
#include <string>

#include "world_model/Map.h"
#include "world_model/MapObject.h"
#include "world_model/Marker.h"
#include "world_model/Portal.h"

namespace worldmodel {

class WorldVocabulary {
public:
    WorldVocabulary();

    std::string toText(MapKind kind) const;
    std::string toText(ObjectRole role) const;
    std::string toText(MarkerKind kind) const;
    std::string toText(PortalKind kind) const;

    std::optional<MapKind> mapKindFrom(const std::string& text) const;
    std::optional<ObjectRole> objectRoleFrom(const std::string& text) const;
    std::optional<MarkerKind> markerKindFrom(const std::string& text) const;
    std::optional<PortalKind> portalKindFrom(const std::string& text) const;

private:
    template <typename Enum>
    static std::string lookupText(Enum kind, const std::map<Enum, std::string>& table) {
        const auto it = table.find(kind);
        return it != table.end() ? it->second : std::string();
    }

    template <typename Enum>
    static std::optional<Enum> lookupEnum(const std::string& text,
                                          const std::map<Enum, std::string>& table) {
        for (const auto& [kind, label]: table) {
            if (label == text) {
                return kind;
            }
        }
        return std::nullopt;
    }

    std::map<MapKind, std::string> mapKinds_;
    std::map<ObjectRole, std::string> objectRoles_;
    std::map<MarkerKind, std::string> markerKinds_;
    std::map<PortalKind, std::string> portalKinds_;
};

}  // namespace worldmodel
