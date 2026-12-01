#include "world/ChatPanel.h"

#include <algorithm>
#include <numeric>

namespace world {

ChatPanelLayout::ChatPanelLayout(const ChatLayout& layout): layout_(layout) {}

int ChatPanelLayout::inputTop(const int windowHeight) const {
    return static_cast<int>(static_cast<double>(windowHeight) * layout_.inputFraction);
}

int ChatPanelLayout::boxWidth(const int windowWidth) const {
    const int maxWidth = std::max(0, windowWidth - 2 * layout_.marginX);
    const int fraction = static_cast<int>(static_cast<double>(windowWidth) * layout_.widthFraction);
    return std::min(fraction, maxWidth);
}

ChatPanel ChatPanelLayout::panels(const int windowWidth, const int windowHeight,
                                  const int inputSurfaceHeight,
                                  const std::vector<int>& historySurfaceHeights) const {
    const int pad = layout_.textPad;
    const int boxWidth = this->boxWidth(windowWidth);
    const int typingTop = inputTop(windowHeight);

    // Crece hacia abajo el inputBox
    PixelBox input;
    if (inputSurfaceHeight > 0) {
        const int room = windowHeight - layout_.marginBottom - typingTop;
        const int height = std::min(inputSurfaceHeight + 2 * pad, room);
        input = PixelBox{layout_.marginX, typingTop, boxWidth, height};
    }

    // El history crece hacia arriba
    PixelBox history;
    const int used = std::accumulate(historySurfaceHeights.begin(), historySurfaceHeights.end(), 0);
    if (used > 0) {
        const int height = std::min(used + 2 * pad, typingTop);
        history = PixelBox{layout_.marginX, typingTop - height, boxWidth, height};
    }

    return ChatPanel{history, input};
}

}  // namespace world
