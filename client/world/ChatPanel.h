#pragma once

#include <vector>

#include "world/ChatLayout.h"
#include "world/PixelBox.h"

namespace world {

struct ChatPanel {

    PixelBox history;
    PixelBox input;
};

class ChatPanelLayout {
public:
    explicit ChatPanelLayout(const ChatLayout& layout);

    int boxWidth(int windowWidth) const;

    ChatPanel panels(int windowWidth, int windowHeight, int inputSurfaceHeight,
                     const std::vector<int>& historySurfaceHeights) const;

private:
    int inputTop(int windowHeight) const;

    ChatLayout layout_;
};

}  // namespace world
