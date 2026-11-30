#include "world/SoundCategoryNames.h"

namespace world {

SoundCategoryNames::SoundCategoryNames():
        names_{
                {"sfx", SoundCategory::Sfx},
                {"music", SoundCategory::Music},
        } {}

std::optional<SoundCategory> SoundCategoryNames::find(const std::string& name) const {
    const auto it = names_.find(name);
    if (it == names_.end()) {
        return std::nullopt;
    }
    return it->second;
}

}  // namespace world
