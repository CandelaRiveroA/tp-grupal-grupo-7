#include "core/ActionSoundTomlReader.h"

#include <map>
#include <string>
#include <utility>

#include "core/ActionSoundKeys.h"
#include "sdl/audio/SoundIdNames.h"
#include "world/ActionNames.h"
#include "world/ConfigError.h"
#include "world/CreatureKindNames.h"
#include "world/TomlConfigReader.h"

namespace core {

ActionSoundTomlReader::ActionSoundTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

ActionSoundTable ActionSoundTomlReader::read() const {
    const world::CreatureKindNames creatures;
    const world::ActionNames actions;
    const sdl::SoundIdNames sounds;
    const std::map<std::string, ActionSoundMoment> moments{
            {kActionMomentStart, ActionSoundMoment::Start},
            {kActionMomentLastFrame, ActionSoundMoment::LastFrame},
    };
    using Kind = world::ConfigErrorKind;

    ActionSoundTable table;
    for (const world::TomlConfigReader& entry:
         world::TomlConfigReader(doc_).tableArray(kKeyActionSound)) {
        const auto creature = creatures.find(entry.nonEmptyString(kKeyActionSoundCreature));
        if (!creature.has_value()) {
            throw world::ConfigError(Kind::InvalidValue, entry.pathFor(kKeyActionSoundCreature));
        }
        const world::ActionKind* action = actions.find(entry.nonEmptyString(kKeyActionSoundAction));
        if (action == nullptr) {
            throw world::ConfigError(Kind::InvalidValue, entry.pathFor(kKeyActionSoundAction));
        }
        const auto sound = sounds.find(entry.nonEmptyString(kKeyActionSoundSound));
        if (!sound.has_value()) {
            throw world::ConfigError(Kind::InvalidValue, entry.pathFor(kKeyActionSoundSound));
        }
        ActionSoundMoment moment = ActionSoundMoment::Start;
        if (entry.hasKey(kKeyActionSoundMoment)) {
            const auto found = moments.find(entry.nonEmptyString(kKeyActionSoundMoment));
            if (found == moments.end()) {
                throw world::ConfigError(Kind::InvalidValue, entry.pathFor(kKeyActionSoundMoment));
            }
            moment = found->second;
        }
        if (!table.sounds.emplace(std::make_pair(*creature, *action), ActionSound{*sound, moment})
                     .second) {
            throw world::ConfigError(Kind::InvalidValue, entry.pathFor(kKeyActionSoundAction));
        }
    }
    return table;
}

}  // namespace core
