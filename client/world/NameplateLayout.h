#pragma once

#include <string>

#include "world/Color.h"
#include "world/ScenePixelMapper.h"
#include "world/WorldConstants.h"

namespace world {

class NameplateLayout {
public:
    explicit NameplateLayout(const std::string& path);

    PixelRect boxUnder(const PixelRect& drawn, int textWidth) const;

    const Color& colorAt(int hour) const;

    const std::string& fontFace() const;
    int fontSize() const;
    bool bold() const;

private:
    std::string fontFace_ = kDefaultFontFace;
    int fontSize_ = 0;
    bool bold_ = false;
    int gap_ = 0;
    int boxHeight_ = 0;
    Color dayColor_{0, 0, 0, 255};
    Color nightColor_{255, 255, 255, 255};
    int nightFromHour_ = 0;
};

}  // namespace world
