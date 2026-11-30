#pragma once

#include <cstddef>

#include "game/PagedModalState.h"

namespace game {

// Estado de presentación del tablón paginado del Centro Comunitario: si está
// abierto, qué página está seleccionada y si el mini-popup de ayuda está
// abierto.
class CommunityPopupState {
public:
    void open();
    void close();
    bool isOpen() const;

    void openHelp();
    void closeHelp();
    bool isHelpOpen() const;

    std::size_t pageIndex(std::size_t pageCount) const;
    void nextPage(std::size_t pageCount);
    void prevPage(std::size_t pageCount);

private:
    PagedModalState pages_;
    bool helpOpen_ = false;
};

}  // namespace game
