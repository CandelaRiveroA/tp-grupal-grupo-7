#ifndef COMMUNITY_SET_REWARDS_H
#define COMMUNITY_SET_REWARDS_H

#include <functional>
#include <unordered_map>

#include "../../game_config.h"

#include "community_center.h"

class World;

class CommunitySetRewards {
private:
    using Reward = std::function<void(World&, const GameConfig&)>;
    std::unordered_map<CommunitySet, Reward> rewards;

public:
    CommunitySetRewards();

    void apply(World& world, CommunitySet set,
               const GameConfig& config = GameConfig::defaults()) const;
};

#endif  // COMMUNITY_SET_REWARDS_H
