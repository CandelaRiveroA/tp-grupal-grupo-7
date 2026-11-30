#include "world/MapIdSetLoader.h"

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/MapIdSetReader.h"

namespace world {

MapIdSet MapIdSetLoader::loadFromFile(const std::string& path, const std::string& table) const {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        if (!doc.hasKey(table)) {
            return MapIdSet();
        }
        return MapIdSetReader().read(doc.getSubtable(table), table);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

}  // namespace world
