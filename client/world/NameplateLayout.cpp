#include "world/NameplateLayout.h"

#include <array>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/NameplateKeys.h"

namespace world {

NameplateLayout::NameplateLayout(const std::string& path) {
    using Kind = ConfigErrorKind;
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        if (doc.hasKey(kNameplateFont)) {
            fontFace_ = doc.getString(kNameplateFont);
        }
        fontSize_ = doc.getInt(kNameplateFontSize);
        if (doc.hasKey(kNameplateBold)) {
            bold_ = doc.getBool(kNameplateBold);
        }
        gap_ = doc.getInt(kNameplateGap);
        boxHeight_ = doc.getInt(kNameplateBoxHeight);
        const std::array<int, 4> day = doc.getIntArray<4>(kNameplateDayColor);
        dayColor_ = Color{day[0], day[1], day[2], day[3]};
        const std::array<int, 4> night = doc.getIntArray<4>(kNameplateNightColor);
        nightColor_ = Color{night[0], night[1], night[2], night[3]};
        nightFromHour_ = doc.getInt(kNameplateNightFromHour);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
    if (fontFace_.empty()) {
        throw ConfigError(Kind::InvalidValue, kNameplateFont);
    }
    if (fontSize_ <= 0) {
        throw ConfigError(Kind::InvalidValue, kNameplateFontSize);
    }
    if (gap_ < 0) {
        throw ConfigError(Kind::InvalidValue, kNameplateGap);
    }
    if (boxHeight_ <= 0) {
        throw ConfigError(Kind::InvalidValue, kNameplateBoxHeight);
    }
}

PixelRect NameplateLayout::boxUnder(const PixelRect& drawn, const int textWidth) const {
    const int feetY = drawn.y + drawn.height;
    const int centerX = drawn.x + drawn.width / 2;
    return PixelRect{centerX - textWidth / 2, feetY + gap_, textWidth, boxHeight_};
}

const Color& NameplateLayout::colorAt(const int hour) const {
    return hour >= nightFromHour_ ? nightColor_ : dayColor_;
}

const std::string& NameplateLayout::fontFace() const { return fontFace_; }

int NameplateLayout::fontSize() const { return fontSize_; }

bool NameplateLayout::bold() const { return bold_; }

}  // namespace world
