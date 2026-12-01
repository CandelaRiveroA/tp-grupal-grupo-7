#include "core/modal/ModalPopup.h"

namespace core {

bool ModalPopup::dismiss(const int /*iteration*/) {
    close();
    return true;
}

void ModalPopup::update(const ModalFrame& /*frame*/) {}

}  // namespace core
