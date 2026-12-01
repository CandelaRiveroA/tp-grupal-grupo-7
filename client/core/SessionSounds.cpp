#include "core/SessionSounds.h"

#include <algorithm>
#include <cstdint>
#include <optional>

#include "game/GameConstants.h"

namespace core {

SessionSounds::SessionSounds(const world::ObtainedSoundCatalog& obtained):
        chat_(), gold_(), obtained_(obtained) {}

std::vector<sdl::SoundId> SessionSounds::soundsFor(const game::LocalWorldView& state) {
    std::vector<sdl::SoundId> sounds;
    if (chat_.update(state.incomingChatVersion)) {
        sounds.push_back(sdl::SoundId::NewMessage);
    }
    if (gold_.update(state.gold)) {
        sounds.push_back(sdl::SoundId::Money);
    }
    if (receivedGift(state)) {
        sounds.push_back(sdl::SoundId::GiveGift);
    }
    for (const game::ViewObtained& event: state.obtained) {
        if (const std::optional<sdl::SoundId> sound = obtained_.soundFor(event.contentId)) {
            sounds.push_back(*sound);
        }
    }
    return sounds;
}

bool SessionSounds::receivedGift(const game::LocalWorldView& state) const {
    if (state.entities.empty()) {
        return false;
    }
    const int localId = state.localPlayer()->id;
    return std::any_of(state.giftAcceptedPlayers.begin(), state.giftAcceptedPlayers.end(),
                       [localId](const std::uint8_t receiver) {
                           return static_cast<int>(receiver) == localId;
                       });
}

}  // namespace core
