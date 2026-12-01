#pragma once

#include <string>
#include <vector>

#include "world/MarketPopupStyle.h"

namespace world {

struct MarketPage {
    std::string title;
    std::vector<MarketItem> items;
};

class MarketPaging {
public:
    explicit MarketPaging(int itemsPerPage);

    std::vector<MarketPage> pagesFrom(const std::vector<MarketSection>& sections) const;

private:
    int itemsPerPage_;
};

}  // namespace world
