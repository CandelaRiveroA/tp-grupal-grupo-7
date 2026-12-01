#include "core/modal/PopupStack.h"

#include <algorithm>

namespace core {

void PopupStack::add(ModalPopup& popup) { popups_.push_back(&popup); }

bool PopupStack::anyOpen() const { return topOpen() != nullptr; }

const ModalPopup* PopupStack::topOpen() const {
    const auto it = std::find_if(popups_.begin(), popups_.end(),
                                 [](const ModalPopup* popup) { return popup->isOpen(); });
    return it == popups_.end() ? nullptr : *it;
}

void PopupStack::closeAll() {
    for (ModalPopup* popup: popups_) {
        popup->close();
    }
}

void PopupStack::closeAllExcept(const ModalPopup& keep) {
    for (ModalPopup* popup: popups_) {
        if (popup != &keep) {
            popup->close();
        }
    }
}

void PopupStack::update(const ModalFrame& frame) {
    for (ModalPopup* popup: popups_) {
        popup->update(frame);
    }
}

bool PopupStack::dismiss(const int iteration) {
    for (ModalPopup* popup: popups_) {
        if (popup->isOpen() && popup->dismiss(iteration)) {
            return true;
        }
    }
    return false;
}

bool PopupStack::routeClick(const game::PointerClick& click, const ModalFrame& frame) {
    const auto it = std::find_if(popups_.begin(), popups_.end(),
                                 [](const ModalPopup* popup) { return popup->isOpen(); });
    if (it == popups_.end()) {
        return false;
    }
    (*it)->onClick(click, frame);
    return true;
}

void PopupStack::draw(const ModalFrame& frame) {
    for (auto it = popups_.rbegin(); it != popups_.rend(); ++it) {
        if ((*it)->isOpen()) {
            (*it)->draw(frame);
        }
    }
}

}  // namespace core
