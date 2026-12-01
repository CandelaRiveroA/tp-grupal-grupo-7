#include "world/DayStageTomlReader.h"

#include <algorithm>
#include <set>

#include "world/ConfigError.h"
#include "world/LightingKeys.h"
#include "world/SceneKeys.h"
#include "world/TomlConfigReader.h"

namespace world {

DayStageTomlReader::DayStageTomlReader(const tomlcfg::TomlDocument& doc):
        doc_(doc),
        stages_{
                {kTimeOfDayDay, TimeOfDay::Day},
                {kStageDusk, TimeOfDay::Dusk},
                {kStageEvening, TimeOfDay::Evening},
                {kTimeOfDayNight, TimeOfDay::Night},
        },
        looks_{
                {kTimeOfDayDay, TimeOfDay::Day},
                {kTimeOfDayNight, TimeOfDay::Night},
        } {}

DayStageTable DayStageTomlReader::read() const {
    using Kind = ConfigErrorKind;
    DayStageTable table;
    std::set<TimeOfDay> seenStages;
    std::set<int> seenHours;
    for (const TomlConfigReader& entry: TomlConfigReader(doc_).tableArray(kKeyStage)) {
        const auto stage = stages_.find(entry.nonEmptyString(kKeyStageId));
        if (stage == stages_.end() || !seenStages.insert(stage->second).second) {
            throw ConfigError(Kind::InvalidValue, entry.pathFor(kKeyStageId));
        }
        const auto look = looks_.find(entry.nonEmptyString(kKeyStageLook));
        if (look == looks_.end()) {
            throw ConfigError(Kind::InvalidValue, entry.pathFor(kKeyStageLook));
        }
        const int fromHour = entry.nonNegativeInt(kKeyStageFromHour);
        if (!seenHours.insert(fromHour).second) {
            throw ConfigError(Kind::InvalidValue, entry.pathFor(kKeyStageFromHour));
        }
        const double night = entry.nonNegativeDouble(kKeyStageNightFactor);
        if (night > 1.0) {
            throw ConfigError(Kind::InvalidValue, entry.pathFor(kKeyStageNightFactor));
        }
        table.stages.push_back(DayStage{stage->second, fromHour, night, look->second});
    }
    if (seenStages.size() != stages_.size()) {
        throw ConfigError(Kind::MissingStructure, kKeyStage);
    }
    std::sort(table.stages.begin(), table.stages.end(),
              [](const DayStage& a, const DayStage& b) { return a.fromHour < b.fromHour; });
    return table;
}

}  // namespace world
