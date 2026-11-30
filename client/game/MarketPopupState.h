#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "game/PagedModalState.h"
#include "world/MarketCatalog.h"
#include "world/MarketOffer.h"
#include "world/MarketOfferResolver.h"
#include "world/MarketPaging.h"

namespace game {

class MarketPopupState {
public:
    explicit MarketPopupState(const world::MarketCatalog& catalog);

    void open(const world::MarketOffer& offer);
    void close();
    bool isOpen() const;
    const std::string& merchantId() const;

    const std::vector<world::MarketPage>& pages() const;
    std::size_t pageIndex() const;
    void nextPage();
    void prevPage();

private:
    world::MarketOfferResolver resolver_;
    world::MarketPaging paging_;
    PagedModalState state_;
    std::string merchantId_;
    std::vector<world::MarketPage> pages_;
};

}  // namespace game
