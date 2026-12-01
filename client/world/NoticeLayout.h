#pragma once

#include <map>
#include <string>

#include "world/AnchorLayout.h"
#include "world/Color.h"
#include "world/PixelBox.h"
#include "world/WorldConstants.h"

namespace world {

struct NoticeLayout {
    std::string sheetImage;
    int cellWidth = 0;
    int cellHeight = 0;

    int border = 0;

    Anchor anchor = Anchor::BottomCenter;
    int marginX = 0;
    int marginY = 0;
    int padX = 0;
    int padY = 0;

    int fontSize = 0;

    std::string fontFace = kDefaultFontFace;
    Color textColor{0, 0, 0, 255};
    int durationTicks = 0;

    std::map<std::string, std::string> texts;

    explicit NoticeLayout(const std::string& path);

    const std::string* textFor(const std::string& id) const;

    PixelBox boxFor(int textWidth, int windowWidth, int windowHeight) const;
};

}  // namespace world
