#include "world_model/WorldVocabulary.h"

#include <string>

namespace worldmodel {

WorldVocabulary::WorldVocabulary():
        mapKinds_{
                {MapKind::Farm, "farm"},
                {MapKind::Town, "town"},
                {MapKind::Cabin, "cabin"},
                {MapKind::Carpentry, "carpentry"},
                {MapKind::Blacksmith, "blacksmith"},
                {MapKind::GeneralStore, "general_store"},
                {MapKind::Ranch, "ranch"},
                {MapKind::Barn, "barn"},
                {MapKind::Dungeon, "dungeon"},
        },
        objectRoles_{
                {ObjectRole::Cabin, "cabin"},
                {ObjectRole::Carpentry, "carpentry"},
                {ObjectRole::Blacksmith, "blacksmith"},
                {ObjectRole::GeneralStore, "general_store"},
                {ObjectRole::Ranch, "ranch"},
                {ObjectRole::Barn, "barn"},
                {ObjectRole::CommunityCenter, "community_center"},
                {ObjectRole::Building, "building"},
                {ObjectRole::Decoration, "decoration"},
        },
        markerKinds_{
                {MarkerKind::Bed, "bed"},
                {MarkerKind::MerchantMarnie, "merchant_marnie"},
                {MarkerKind::MerchantClint, "merchant_clint"},
                {MarkerKind::MerchantPierre, "merchant_pierre"},
                {MarkerKind::MerchantRobin, "merchant_robin"},
                {MarkerKind::GeneralWindow, "general_window"},
                {MarkerKind::CoopWindow, "coop_window"},
                {MarkerKind::SmallWindow, "small_window"},
        },
        portalKinds_{
                {PortalKind::TownEntrance, "town_entrance"},
                {PortalKind::FarmEntrance, "farm_entrance"},
                {PortalKind::DungeonEntrance, "dungeon_entrance"},
                {PortalKind::StairsDown, "stairs_down"},
                {PortalKind::DungeonExit, "dungeon_exit"},
                {PortalKind::InteriorExit, "interior_exit"},
                {PortalKind::Link, "link"},
        } {}

std::string WorldVocabulary::toText(MapKind kind) const { return lookupText(kind, mapKinds_); }

std::string WorldVocabulary::toText(ObjectRole role) const {
    return lookupText(role, objectRoles_);
}

std::string WorldVocabulary::toText(MarkerKind kind) const {
    return lookupText(kind, markerKinds_);
}

std::string WorldVocabulary::toText(PortalKind kind) const {
    return lookupText(kind, portalKinds_);
}

std::optional<MapKind> WorldVocabulary::mapKindFrom(const std::string& text) const {
    return lookupEnum(text, mapKinds_);
}

std::optional<ObjectRole> WorldVocabulary::objectRoleFrom(const std::string& text) const {
    return lookupEnum(text, objectRoles_);
}

std::optional<MarkerKind> WorldVocabulary::markerKindFrom(const std::string& text) const {
    return lookupEnum(text, markerKinds_);
}

std::optional<PortalKind> WorldVocabulary::portalKindFrom(const std::string& text) const {
    return lookupEnum(text, portalKinds_);
}

}  // namespace worldmodel
