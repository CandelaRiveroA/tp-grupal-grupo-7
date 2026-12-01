#pragma once

#include <string>

#include "world/Color.h"
#include "world/WorldConstants.h"

namespace world {

struct ChatLayout {

    std::string sheetImage;
    int sheetCellWidth;
    int sheetCellHeight;

    int sheetBorder;

    double widthFraction;

    int marginX;
    int marginBottom;

    double inputFraction;

    int textPad;
    int fontSize;

    std::string fontFace = kDefaultFontFace;
    Color textColor;

    int previewAlpha;
    int previewRows;

    std::string systemName;

    int lineHeight() const;
};

}  // namespace world
