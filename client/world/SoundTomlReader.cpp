#include "world/SoundTomlReader.h"

#include <string>

#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/SoundCategoryNames.h"
#include "world/TomlConfigReader.h"

namespace world {

SoundTomlReader::SoundTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

SoundFileCatalog SoundTomlReader::read() const {
    const SoundCategoryNames categories;
    SoundFileCatalog catalog;
    for (const TomlConfigReader& entry: TomlConfigReader(doc_).tableArray(kKeySound)) {
        const std::string id = entry.nonEmptyString(kKeySoundId);
        const std::string category = entry.nonEmptyString(kKeySoundCategory);
        const std::optional<SoundCategory> known = categories.find(category);
        if (!known.has_value()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, entry.pathFor(kKeySoundCategory));
        }
        const SoundFile file{entry.nonEmptyString(kKeySoundFile), *known};
        if (!catalog.sounds.emplace(id, file).second) {
            throw ConfigError(ConfigErrorKind::InvalidValue, entry.pathFor(kKeySoundId));
        }
    }
    return catalog;
}

}  // namespace world
