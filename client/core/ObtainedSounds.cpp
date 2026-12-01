#include "core/ObtainedSounds.h"

#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/TomlKeys.h"

namespace core {

ObtainedSounds::ObtainedSounds(const world::ObtainedSoundCatalog& catalog):
        catalog_(catalog), names_() {
    requireKnownNames();
}

std::optional<sdl::SoundId> ObtainedSounds::soundFor(const std::string& contentId) const {
    const std::optional<std::string> name = catalog_.soundNameFor(contentId);
    if (!name.has_value()) {
        return std::nullopt;
    }
    return names_.find(*name);
}

void ObtainedSounds::requireKnownNames() const {
    for (const std::string& name: catalog_.soundNames()) {
        if (!names_.find(name).has_value()) {
            throw world::ConfigError(
                    world::ConfigErrorKind::InvalidValue,
                    std::string(world::kKeyObtainedSounds) + world::kPathSeparator + name);
        }
    }
}

}  // namespace core
