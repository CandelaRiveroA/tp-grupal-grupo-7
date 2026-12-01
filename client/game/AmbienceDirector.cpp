#include "game/AmbienceDirector.h"

#include <vector>

namespace game {

AmbienceDirector::AmbienceDirector(const world::AmbienceCatalog& catalog, AmbienceOutput& output):
        catalog_(catalog),
        output_(output),
        applied_(),
        track_(),
        musicSilenced_(false),
        overlays_() {}

void AmbienceDirector::update(const std::string& mapId, const int hour) {
    const std::pair<std::string, int> current{mapId, hour};
    if (applied_ == current) {
        return;
    }
    applied_ = current;
    applyTrack(mapId, hour);
    applyOverlays(hour);
}

void AmbienceDirector::applyTrack(const std::string& mapId, const int hour) {
    if (musicSilenced_) {
        return;
    }
    const std::string track = catalog_.trackFor(mapId, hour);
    if (track == track_) {
        return;
    }
    if (track.empty()) {
        output_.stopMusic();
    } else {
        output_.playMusic(track);
    }
    track_ = track;
}

void AmbienceDirector::applyOverlays(const int hour) {
    std::map<std::string, std::string> wanted;
    for (const world::AmbienceOverlay& overlay: catalog_.overlaysAt(hour)) {
        wanted[overlay.id] = overlay.file;
    }
    for (auto it = overlays_.begin(); it != overlays_.end();) {
        if (wanted.count(it->first) == 0) {
            output_.stopOverlay(it->second);
            it = overlays_.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& entry: wanted) {
        if (overlays_.count(entry.first) == 0) {
            output_.startOverlay(entry.second);
            overlays_[entry.first] = entry.second;
        }
    }
}

void AmbienceDirector::silenceMusic(const bool silenced) {
    if (silenced == musicSilenced_) {
        return;
    }
    musicSilenced_ = silenced;
    if (silenced) {
        if (!track_.empty()) {
            output_.stopMusic();
            track_.clear();
        }
        return;
    }
    applied_.reset();
}

void AmbienceDirector::stop() {
    for (const auto& entry: overlays_) {
        output_.stopOverlay(entry.second);
    }
    overlays_.clear();
    if (!track_.empty()) {
        output_.stopMusic();
        track_.clear();
    }
    applied_.reset();
}

}  // namespace game
