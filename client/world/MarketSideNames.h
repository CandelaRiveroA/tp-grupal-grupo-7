#pragma once

#include <map>
#include <optional>
#include <string>

#include "world/MarketOffer.h"

namespace world {

class MarketSideNames {
public:
    MarketSideNames();

    std::optional<MarketSide> find(const std::string& name) const;

    const std::map<std::string, MarketSide>& entries() const;

private:
    std::map<std::string, MarketSide> sides_;
};

}  // namespace world
