#include "game/VictoryPopupState.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "game/GameConstants.h"
#include "world/CreatureCatalog.h"

namespace game {

VictoryPopupState::VictoryPopupState() = default;

bool VictoryPopupState::observe(const LocalWorldView& view, const int screenW, const int screenH,
                                const world::VictoryConfettiSpec& spec) {
    const bool risingEdge = view.victory && !wasVictoryEvent_;
    wasVictoryEvent_ = view.victory;
    bool openedNow = false;
    if (risingEdge && !open_) {
        open_ = true;
        animationTick_ = 0;
        spawnParticles(screenW, screenH, spec);
        openedNow = true;
    }
    if (open_) {
        players_ = resolvePlayers(view);
        ++animationTick_;
        advanceParticles(screenW, screenH, spec);
    }
    return openedNow;
}

void VictoryPopupState::close() {
    open_ = false;
    particles_.clear();
    players_.clear();
}

bool VictoryPopupState::isOpen() const { return open_; }

int VictoryPopupState::animationTick() const { return animationTick_; }

const std::vector<ConfettiParticle>& VictoryPopupState::particles() const { return particles_; }

const std::vector<CharacterAppearance>& VictoryPopupState::players() const { return players_; }

std::vector<CharacterAppearance> VictoryPopupState::resolvePlayers(
        const LocalWorldView& view) const {
    std::optional<CharacterAppearance> local;
    std::vector<CharacterAppearance> others;

    if (!view.worldMapPlayers.empty()) {
        for (const ViewMapPlayer& player: view.worldMapPlayers) {
            if (player.isLocal && !local.has_value()) {
                local = player.appearance;
            } else {
                others.push_back(player.appearance);
            }
        }
    } else {
        for (std::size_t i = 0; i < view.entities.size(); ++i) {
            const ViewEntity& entity = view.entities[i];
            if (entity.kind != world::CreatureKind::Player) {
                continue;
            }
            if (i == kLocalPlayerIndex && !local.has_value()) {
                local = entity.appearance;
            } else {
                others.push_back(entity.appearance);
            }
        }
    }

    if (local.has_value()) {
        const std::size_t centerIndex = others.size() / 2;
        others.insert(others.begin() + static_cast<std::ptrdiff_t>(centerIndex), *local);
    }
    return others;
}

void VictoryPopupState::spawnParticles(const int screenW, const int screenH,
                                       const world::VictoryConfettiSpec& spec) {
    particles_.clear();
    if (spec.count <= 0 || screenW <= 0 || screenH <= 0) {
        return;
    }
    const std::size_t paletteCount = std::max<std::size_t>(1, spec.palette.size());
    particles_.reserve(static_cast<std::size_t>(spec.count));
    for (int i = 0; i < spec.count; ++i) {
        ConfettiParticle p;
        p.baseX = randomRange(0, screenW - 1);
        p.x = p.baseX;
        p.y = -randomRange(0, screenH);
        p.speedY = randomRange(spec.minSpeed, spec.maxSpeed);
        p.phase = static_cast<double>(randomRange(0, 628)) / 100.0;
        p.size = randomRange(spec.minSize, spec.maxSize);
        p.colorIndex = static_cast<std::size_t>(nextRandom()) % paletteCount;
        particles_.push_back(p);
    }
}

void VictoryPopupState::advanceParticles(const int screenW, const int screenH,
                                         const world::VictoryConfettiSpec& spec) {
    for (ConfettiParticle& p: particles_) {
        p.y += p.speedY;
        p.phase += spec.swaySpeed;
        p.x = p.baseX + static_cast<int>(std::lround(std::sin(p.phase) * spec.swayAmplitude));
        if (p.y > screenH) {
            p.y = -p.size;
            p.baseX = (screenW > 1) ? randomRange(0, screenW - 1) : 0;
            p.x = p.baseX;
        }
    }
}

std::uint32_t VictoryPopupState::nextRandom() {
    rngState_ = rngState_ * 1664525u + 1013904223u;
    return rngState_;
}

int VictoryPopupState::randomRange(const int minVal, const int maxVal) {
    if (maxVal <= minVal) {
        return minVal;
    }
    const std::uint32_t span = static_cast<std::uint32_t>(maxVal - minVal + 1);
    return minVal + static_cast<int>(nextRandom() % span);
}

}  // namespace game
