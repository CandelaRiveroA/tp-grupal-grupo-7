#include "game/AmbientSoundScheduler.h"

#include <optional>
#include <utility>

#include "game/AmbientSoundConstants.h"
#include "game/LocalWorldView.h"

namespace game {

AmbientSoundScheduler::AmbientSoundScheduler(): random_(kAmbientSoundSeed) {}

const std::vector<ViewSoundEvent>& AmbientSoundScheduler::update(
        const std::vector<ViewEntity>& entities, const int iteration) {
    events_.clear();
    std::map<int, Track> alive;
    for (const ViewEntity& entity: entities) {
        const std::optional<CueKind> cue = cues_.cueOf(entity.kind);
        if (!cue.has_value()) {
            continue;
        }
        const auto found = tracks_.find(entity.id);
        if (found == tracks_.end() || found->second.kind != entity.kind) {
            // Entidad nueva (o id reusado por otra especie): arranca
            // con su propio período para no sonar en el mismo tick.
            alive.emplace(entity.id, Track{entity.kind, iteration + randomPeriod()});
            continue;
        }
        Track track = found->second;
        if (iteration >= track.nextIteration) {
            events_.push_back(ViewSoundEvent{entity.id, cue.value()});
            track.nextIteration = iteration + randomPeriod();
        }
        alive.emplace(entity.id, track);
    }
    tracks_ = std::move(alive);
    return events_;
}

int AmbientSoundScheduler::randomPeriod() {
    std::uniform_int_distribution<int> pick(kMinAmbientSoundPeriodTicks,
                                            kMaxAmbientSoundPeriodTicks);
    return pick(random_);
}

}  // namespace game
