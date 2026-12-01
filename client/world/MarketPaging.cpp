#include "world/MarketPaging.h"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace world {

MarketPaging::MarketPaging(const int itemsPerPage): itemsPerPage_(std::max(1, itemsPerPage)) {}

std::vector<MarketPage> MarketPaging::pagesFrom(const std::vector<MarketSection>& sections) const {
    const std::size_t perPage = static_cast<std::size_t>(itemsPerPage_);
    std::vector<MarketPage> pages;
    for (const MarketSection& section: sections) {
        for (std::size_t first = 0; first < section.items.size(); first += perPage) {
            const std::size_t last = std::min(section.items.size(), first + perPage);
            MarketPage page;
            page.title = section.title;
            page.items.assign(section.items.begin() + static_cast<long>(first),
                              section.items.begin() + static_cast<long>(last));
            pages.push_back(std::move(page));
        }
    }
    return pages;
}

}  // namespace world
