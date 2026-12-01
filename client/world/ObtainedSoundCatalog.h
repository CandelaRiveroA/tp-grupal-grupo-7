#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace world {

class ObtainedSoundCatalog {
public:
    void add(const std::string& soundName, const std::string& contentId);

    bool has(const std::string& contentId) const;

    std::optional<std::string> soundNameFor(const std::string& contentId) const;

    std::vector<std::string> soundNames() const;

private:
    std::map<std::string, std::string> soundByContent_;
};

}  // namespace world
