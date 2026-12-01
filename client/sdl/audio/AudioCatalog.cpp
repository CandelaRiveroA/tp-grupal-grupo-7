#include "sdl/audio/AudioCatalog.h"

#include <cstddef>

#include "sdl/audio/SoundIdNames.h"
#include "world/ConfigError.h"

namespace sdl {

SoundCatalog::SoundCatalog(const world::SoundFileCatalog& files): specs_{} {
    const SoundIdNames names;
    std::array<bool, kSoundCount> declared{};
    for (const auto& [name, file]: files.sounds) {
        const std::optional<SoundId> id = names.find(name);
        if (!id.has_value()) {
            throw world::ConfigError(world::ConfigErrorKind::InvalidValue, "sound." + name);
        }
        const std::size_t index = static_cast<std::size_t>(*id);
        specs_[index] = SoundSpec{file.file, file.category};
        declared[index] = true;
    }
    for (const auto& [name, id]: names.entries()) {
        if (!declared[static_cast<std::size_t>(id)]) {
            throw world::ConfigError(world::ConfigErrorKind::MissingStructure, "sound." + name);
        }
    }
}

const SoundSpec& SoundCatalog::spec(const SoundId id) const {
    return specs_[static_cast<std::size_t>(id)];
}

}  // namespace sdl
