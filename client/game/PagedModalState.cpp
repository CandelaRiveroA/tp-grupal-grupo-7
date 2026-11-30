#include "game/PagedModalState.h"

namespace game {

void PagedModalState::open() { open_ = true; }

void PagedModalState::close() { open_ = false; }

bool PagedModalState::isOpen() const { return open_; }

std::size_t PagedModalState::pageIndex(const std::size_t pageCount) const {
    if (pageCount == 0) {
        return 0;
    }
    return pageIndex_ % pageCount;
}

void PagedModalState::nextPage(const std::size_t pageCount) {
    if (pageCount == 0) {
        return;
    }
    pageIndex_ = (pageIndex_ + 1) % pageCount;
}

void PagedModalState::prevPage(const std::size_t pageCount) {
    if (pageCount == 0) {
        return;
    }
    pageIndex_ = (pageIndex_ % pageCount + pageCount - 1) % pageCount;
}

void PagedModalState::resetPage() { pageIndex_ = 0; }

}  // namespace game
