#pragma once

#include <map>
#include <string>

namespace game {

class SceneTransition {
public:
    explicit SceneTransition(int fadeTicks);

    void changeTo(const std::string& scene, bool holdAtBlack = false);

    void tick(int iteration);

    bool active() const;

    bool holding() const;

    void release();

    int alpha() const;

    bool swapDue() const;

    void consumeSwap();

    const std::string& scene() const;

private:
    enum class Phase {
        Idle,
        FadingOut,
        Holding,
        FadingIn,
    };

    void upgradeToHold(const std::string& scene);

    void tickIdle(int iteration);
    void tickFadingOut(int iteration);
    void tickHolding(int iteration);
    void tickFadingIn(int iteration);

    int elapsedAt(int iteration);

    using PhaseTicker = void (SceneTransition::*)(int);

    int fadeTicks_;
    bool holdAtBlack_ = false;
    Phase phase_ = Phase::Idle;
    std::string scene_;
    int startIteration_ = -1;

    int resumeElapsed_ = 0;
    int alpha_ = 0;
    bool swapPending_ = false;

    std::map<Phase, PhaseTicker> phaseTickers_;
};

}  // namespace game
