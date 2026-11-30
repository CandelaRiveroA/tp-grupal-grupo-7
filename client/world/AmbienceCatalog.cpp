#include "world/AmbienceCatalog.h"

#include <cstddef>
#include <optional>
#include <utility>

namespace world {

AmbienceCatalog::AmbienceCatalog(std::vector<AmbiencePeriod> periods,
                                 std::vector<Ambience> ambiences,
                                 std::vector<AmbienceOverlay> overlays):
        periods_(std::move(periods)),
        ambiences_(std::move(ambiences)),
        overlays_(std::move(overlays)) {}

std::string AmbienceCatalog::periodAt(const int hour) const {
    for (const AmbiencePeriod& period: periods_) {
        if (period.window.contains(hour)) {
            return period.id;
        }
    }
    return std::string();
}

const Ambience* AmbienceCatalog::ambienceFor(const std::string& mapId) const {
    const Ambience* best = nullptr;
    std::size_t bestLength = 0;
    for (const Ambience& ambience: ambiences_) {
        const std::optional<std::size_t> length = ambience.maps.matchLength(mapId);
        if (length.has_value() && (best == nullptr || *length > bestLength)) {
            best = &ambience;
            bestLength = *length;
        }
    }
    return best;
}

std::string AmbienceCatalog::trackFor(const std::string& mapId, const int hour) const {
    const Ambience* ambience = ambienceFor(mapId);
    if (ambience == nullptr) {
        return std::string();
    }
    const auto found = ambience->tracks.find(periodAt(hour));
    return found != ambience->tracks.end() ? found->second : ambience->fallback;
}

std::vector<AmbienceOverlay> AmbienceCatalog::overlaysAt(const int hour) const {
    std::vector<AmbienceOverlay> active;
    for (const AmbienceOverlay& overlay: overlays_) {
        if (overlay.window.contains(hour)) {
            active.push_back(overlay);
        }
    }
    return active;
}

const std::vector<AmbiencePeriod>& AmbienceCatalog::periods() const { return periods_; }

const std::vector<Ambience>& AmbienceCatalog::ambiences() const { return ambiences_; }

const std::vector<AmbienceOverlay>& AmbienceCatalog::overlays() const { return overlays_; }

}  // namespace world
