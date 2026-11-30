#pragma once

#include <cstddef>

namespace game {

class PagedModalState {
public:
    void open();
    void close();
    bool isOpen() const;

    std::size_t pageIndex(std::size_t pageCount) const;
    void nextPage(std::size_t pageCount);
    void prevPage(std::size_t pageCount);
    void resetPage();

private:
    bool open_ = false;
    std::size_t pageIndex_ = 0;
};

}  // namespace game
