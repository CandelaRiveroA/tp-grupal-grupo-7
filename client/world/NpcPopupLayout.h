#pragma once

#include "world/NpcVisuals.h"
#include "world/PagedModal.h"
#include "world/PixelBox.h"

namespace world {

class NpcPopupLayout {
public:
    NpcPopupLayout(int screenW, int screenH, const NpcPopupStyle& style, int textHeight);

    const ModalShellLayout& shell() const;
    const PixelBox& portraitBox() const;
    const PixelBox& textBox() const;

private:
    ModalShellLayout shell_;
    PixelBox portraitBox_{};
    PixelBox textBox_{};
};

}  // namespace world
