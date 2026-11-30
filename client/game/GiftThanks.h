#pragma once

#include <cstdint>
#include <map>
#include <vector>

#include "game/LocalWorldView.h"
#include "game/ViewDecorator.h"

namespace game {

// Duración visual del agradecimiento, por ID estable y para cualquier jugador.
class GiftThanks: public ViewDecorator {
private:
    std::map<int, int> remaining_;

public:
    void update(const std::vector<uint8_t>& acceptedPlayers, int durationTicks);
    void decorate(LocalWorldView& view) const override;
};

}  // namespace game
