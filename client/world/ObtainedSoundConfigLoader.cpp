#include "world/ObtainedSoundConfigLoader.h"

#include <vector>

#include "toml/TomlDocument.h"
#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/TomlKeys.h"

namespace world {

ObtainedSoundCatalog ObtainedSoundConfigLoader::loadFromFile(const std::string& path) const {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        return read(doc);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

ObtainedSoundCatalog ObtainedSoundConfigLoader::read(const tomlcfg::TomlDocument& doc) const {
    ObtainedSoundCatalog catalog;
    if (!doc.hasKey(kKeyObtainedSounds)) {
        return catalog;
    }
    const std::vector<tomlcfg::TomlDocument> entries = doc.getTableArray(kKeyObtainedSounds);
    for (std::size_t index = 0; index < entries.size(); ++index) {
        const tomlcfg::TomlDocument& entry = entries[index];
        const std::string sound = entry.getString(kKeyObtainedSound);
        if (sound.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, entryPath(index, kKeyObtainedSound));
        }
        for (const std::string& content: entry.getStringArray(kKeyObtainedContents)) {
            if (content.empty() || catalog.has(content)) {
                throw ConfigError(ConfigErrorKind::InvalidValue,
                                  entryPath(index, kKeyObtainedContents));
            }
            catalog.add(sound, content);
        }
    }
    return catalog;
}

std::string ObtainedSoundConfigLoader::entryPath(const std::size_t index,
                                                 const std::string& key) const {
    return std::string(kKeyObtainedSounds) + kPathSeparator + std::to_string(index) +
           kPathSeparator + key;
}

}  // namespace world
