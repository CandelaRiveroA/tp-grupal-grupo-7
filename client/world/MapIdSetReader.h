#pragma once

#include <string>
#include <vector>

#include "world/MapIdSet.h"

namespace tomlcfg {
class TomlDocument;
}

namespace world {

class MapIdSetReader {
public:
    MapIdSet read(const tomlcfg::TomlDocument& section, const std::string& path) const;

private:
    std::vector<std::string> readList(const tomlcfg::TomlDocument& section, const std::string& key,
                                      const std::string& path) const;
};

}  // namespace world
