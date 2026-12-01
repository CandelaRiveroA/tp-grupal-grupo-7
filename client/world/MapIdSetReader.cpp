#include "world/MapIdSetReader.h"

#include <algorithm>
#include <utility>

#include "toml/TomlDocument.h"
#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/TomlKeys.h"

namespace world {

MapIdSet MapIdSetReader::read(const tomlcfg::TomlDocument& section, const std::string& path) const {
    std::vector<std::string> ids = readList(section, kKeyMapIds, path);
    std::vector<std::string> prefixes = readList(section, kKeyMapPrefixes, path);
    return MapIdSet(std::move(ids), std::move(prefixes));
}

std::vector<std::string> MapIdSetReader::readList(const tomlcfg::TomlDocument& section,
                                                  const std::string& key,
                                                  const std::string& path) const {
    if (!section.hasKey(key)) {
        return {};
    }
    const std::vector<std::string> values = section.getStringArray(key);
    const bool hasEmpty = std::any_of(values.begin(), values.end(),
                                      [](const std::string& value) { return value.empty(); });
    if (hasEmpty) {
        throw ConfigError(ConfigErrorKind::InvalidValue, path + kPathSeparator + key);
    }
    return values;
}

}  // namespace world
