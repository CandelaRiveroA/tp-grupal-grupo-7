#include "game/CommunityPopupState.h"

namespace game {

void CommunityPopupState::open() { pages_.open(); }

void CommunityPopupState::close() {
    pages_.close();
    helpOpen_ = false;
}

bool CommunityPopupState::isOpen() const { return pages_.isOpen(); }

void CommunityPopupState::openHelp() { helpOpen_ = true; }

void CommunityPopupState::closeHelp() { helpOpen_ = false; }

bool CommunityPopupState::isHelpOpen() const { return helpOpen_; }

std::size_t CommunityPopupState::pageIndex(const std::size_t pageCount) const {
    return pages_.pageIndex(pageCount);
}

void CommunityPopupState::nextPage(const std::size_t pageCount) {
    if (pageCount == 0) {
        return;
    }
    helpOpen_ = false;
    pages_.nextPage(pageCount);
}

void CommunityPopupState::prevPage(const std::size_t pageCount) {
    if (pageCount == 0) {
        return;
    }
    helpOpen_ = false;
    pages_.prevPage(pageCount);
}

}  // namespace game
