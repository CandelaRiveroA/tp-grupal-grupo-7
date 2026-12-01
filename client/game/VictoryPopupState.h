#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "common/model/draft/CharacterAppearance.h"
#include "game/LocalWorldView.h"
#include "world/VictoryLayout.h"

namespace game {

struct ConfettiParticle {
    int baseX = 0;
    int x = 0;
    int y = 0;
    int speedY = 1;
    double phase = 0.0;
    int size = 4;
    std::size_t colorIndex = 0;
};

// Estado de presentación del modal de finalización: apertura al recibir
// ServerVictory (en flanco de subida), lista ordenada de participantes y
// animación de confeti/destellos.
class VictoryPopupState {
public:
    VictoryPopupState();

    bool observe(const LocalWorldView& view, int screenW, int screenH,
                 const world::VictoryConfettiSpec& spec);
    void close();

    bool isOpen() const;
    int animationTick() const;
    const std::vector<ConfettiParticle>& particles() const;
    const std::vector<CharacterAppearance>& players() const;

private:
    std::vector<CharacterAppearance> resolvePlayers(const LocalWorldView& view) const;
    void spawnParticles(int screenW, int screenH, const world::VictoryConfettiSpec& spec);
    void advanceParticles(int screenW, int screenH, const world::VictoryConfettiSpec& spec);
    std::uint32_t nextRandom();
    int randomRange(int minVal, int maxVal);

    bool open_ = false;
    bool wasVictoryEvent_ = false;
    int animationTick_ = 0;
    std::uint32_t rngState_ = 0x5EED2026u;
    std::vector<ConfettiParticle> particles_;
    std::vector<CharacterAppearance> players_;
};

}  // namespace game
