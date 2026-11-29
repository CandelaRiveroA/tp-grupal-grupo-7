#include "core/ObtainedSounds.h"

#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/TomlKeys.h"

namespace core {

ObtainedSounds::ObtainedSounds(const world::ObtainedSoundCatalog& catalog)
	: catalog_(catalog),
	  names_{
		  {world::kObtainedMineralSound, sdl::SoundId::MineralObtained},
	  } {
	requireKnownNames();
}

std::optional<sdl::SoundId> ObtainedSounds::soundFor(const std::string& contentId) const {
	const std::optional<std::string> name = catalog_.soundNameFor(contentId);
	if (!name.has_value()) {
		return std::nullopt;
	}
	return names_.at(*name);
}

void ObtainedSounds::requireKnownNames() const {
	for (const std::string& name : catalog_.soundNames()) {
		if (names_.count(name) == 0) {
			throw world::ConfigError(world::ConfigErrorKind::InvalidValue,
						 std::string(world::kKeyObtainedSounds) +
							 world::kPathSeparator + name);
		}
	}
}

}
