#pragma once

#include <map>
#include <utility>
#include <vector>

#include "core/ActionSoundTable.h"
#include "game/ActionStartCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "world/CharacterAppearance.h"
#include "world/CharacterCatalog.h"

namespace core {

class ActionSounds {
public:
    ActionSounds(const world::CharacterCatalog& characters, const ActionSoundTable& table);

    std::vector<sdl::SoundId> update(const game::LocalWorldView& view, int iteration);

private:
    struct PendingSound {
        int entityId;
        world::ActionKind action;
        int dueIteration;
        sdl::SoundId sound;
    };

    int lastFrameTick(const game::ActionStart& start) const;

    const world::CharacterCatalog& characters_;
    game::ActionStartCue cue_;
    ActionSoundTable table_;
    std::vector<PendingSound> pending_;
};

}  // namespace core
