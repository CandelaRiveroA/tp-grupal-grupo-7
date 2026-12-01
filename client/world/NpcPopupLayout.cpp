#include "world/NpcPopupLayout.h"

#include <algorithm>

namespace world {

NpcPopupLayout::NpcPopupLayout(const int screenW, const int screenH, const NpcPopupStyle& style,
                               const int textHeight):
        shell_(screenW, screenH, style.shell,
               PixelSize{2 * (style.shell.framePad + style.padding) + style.portraitSize.width +
                                 style.gap + style.textWidth,
                         2 * (style.shell.framePad + style.padding) +
                                 std::max(style.portraitSize.height, textHeight)}) {
    const PixelBox content = shell_.panel().inset(style.shell.framePad + style.padding);
    portraitBox_ = PixelBox{
            content.x,
            content.y + (content.height - style.portraitSize.height) / 2,
            style.portraitSize.width,
            style.portraitSize.height,
    };
    const int textX = content.x + style.portraitSize.width + style.gap;
    const int textY = content.y + std::max(0, (content.height - textHeight) / 2);
    textBox_ = PixelBox{
            textX,
            textY,
            std::max(1, content.x + content.width - textX),
            std::max(1, content.y + content.height - textY),
    };
}

const ModalShellLayout& NpcPopupLayout::shell() const { return shell_; }

const PixelBox& NpcPopupLayout::portraitBox() const { return portraitBox_; }

const PixelBox& NpcPopupLayout::textBox() const { return textBox_; }

}  // namespace world
