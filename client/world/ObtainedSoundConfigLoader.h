#pragma once

#include <cstddef>
#include <string>

#include "world/ObtainedSoundCatalog.h"

namespace tomlcfg {
class TomlDocument;
}

namespace world {

class ObtainedSoundConfigLoader {
public:
    ObtainedSoundCatalog loadFromFile(const std::string& path) const;

private:
    ObtainedSoundCatalog read(const tomlcfg::TomlDocument& doc) const;

    std::string entryPath(std::size_t index, const std::string& key) const;
};

}  // namespace world
