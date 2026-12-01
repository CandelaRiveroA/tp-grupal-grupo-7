#include "world/MapIdSet.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace world {

MapIdSet::MapIdSet(std::vector<std::string> ids, std::vector<std::string> prefixes):
        ids_(std::move(ids)), prefixes_(std::move(prefixes)) {}

bool MapIdSet::contains(const std::string& mapId) const { return matchLength(mapId).has_value(); }

std::optional<std::size_t> MapIdSet::matchLength(const std::string& mapId) const {
    if (std::find(ids_.begin(), ids_.end(), mapId) != ids_.end()) {
        return std::numeric_limits<std::size_t>::max();
    }
    std::optional<std::size_t> best;
    for (const std::string& prefix: prefixes_) {
        if (!prefix.empty() && startsWith(mapId, prefix) &&
            (!best.has_value() || prefix.size() > *best)) {
            best = prefix.size();
        }
    }
    return best;
}

bool MapIdSet::empty() const { return ids_.empty() && prefixes_.empty(); }

const std::vector<std::string>& MapIdSet::ids() const { return ids_; }

const std::vector<std::string>& MapIdSet::prefixes() const { return prefixes_; }

bool MapIdSet::startsWith(const std::string& text, const std::string& prefix) const {
    return text.compare(0, prefix.size(), prefix) == 0;
}

}  // namespace world
