#include "game/MarketPopupState.h"

#include <utility>

namespace game {

MarketPopupState::MarketPopupState(const world::MarketCatalog& catalog):
        resolver_(catalog), paging_(catalog.style().card.perPage) {}

void MarketPopupState::open(const world::MarketOffer& offer) {
    std::vector<world::MarketPage> pages = paging_.pagesFrom(resolver_.sectionsFrom(offer));
    if (pages.empty()) {
        return;
    }
    pages_ = std::move(pages);
    merchantId_ = offer.merchantId;
    state_.resetPage();
    state_.open();
}

void MarketPopupState::close() {
    state_.close();
    merchantId_.clear();
    pages_.clear();
}

bool MarketPopupState::isOpen() const { return state_.isOpen(); }

const std::string& MarketPopupState::merchantId() const { return merchantId_; }

const std::vector<world::MarketPage>& MarketPopupState::pages() const { return pages_; }

std::size_t MarketPopupState::pageIndex() const { return state_.pageIndex(pages_.size()); }

void MarketPopupState::nextPage() { state_.nextPage(pages_.size()); }

void MarketPopupState::prevPage() { state_.prevPage(pages_.size()); }

}  // namespace game
