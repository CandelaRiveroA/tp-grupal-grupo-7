#include "world/ObtainedSoundCatalog.h"

#include <set>

namespace world {

void ObtainedSoundCatalog::add(const std::string& soundName, const std::string& contentId) {
    soundByContent_[contentId] = soundName;
}

bool ObtainedSoundCatalog::has(const std::string& contentId) const {
    return soundByContent_.count(contentId) > 0;
}

std::optional<std::string> ObtainedSoundCatalog::soundNameFor(const std::string& contentId) const {
    const auto found = soundByContent_.find(contentId);
    if (found == soundByContent_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::vector<std::string> ObtainedSoundCatalog::soundNames() const {
    std::set<std::string> unique;
    for (const auto& entry: soundByContent_) {
        unique.insert(entry.second);
    }
    return std::vector<std::string>(unique.begin(), unique.end());
}

}  // namespace world
