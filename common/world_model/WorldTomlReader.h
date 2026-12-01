#pragma once

#include <string>

#include "toml/TomlDocument.h"
#include "world_model/FieldReader.h"
#include "world_model/Map.h"
#include "world_model/World.h"
#include "world_model/WorldVocabulary.h"

namespace worldmodel {

class WorldTomlReader {
public:
    explicit WorldTomlReader(const tomlcfg::TomlDocument& doc);

    World read() const;

private:
    void readWorld(World& world) const;
    Map readMap(const World& world, const std::string& id) const;
    void readObjects(const World& world, const std::string& mapPath, Map& map) const;
    MapObject readObject(const World& world, const std::string& path) const;
    void readMarkers(const std::string& mapPath, Map& map) const;
    Marker readMarker(const std::string& path) const;
    void readPortals(const std::string& mapPath, Map& map) const;
    Portal readPortal(const std::string& path) const;

    const tomlcfg::TomlDocument& doc_;
    FieldReader fields_;
    WorldVocabulary vocabulary_;
};

}  // namespace worldmodel
