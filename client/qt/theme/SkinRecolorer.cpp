#include "SkinRecolorer.h"

#include <algorithm>
#include <array>
#include <iterator>

#include "qt/theme/CharacterSheetRects.h"

SkinRecolorer::SkinRecolorer(const QImage& skins): skins_(skins) {}

int SkinRecolorer::count() const { return std::max(1, skins_.height()); }

QImage SkinRecolorer::recolor(const QImage& image, int row) const {
    QImage result = image.convertToFormat(QImage::Format_ARGB32);
    if (skins_.isNull() || skins_.width() < CharacterSheetRects::kSkinWitnessCount) {
        return result;
    }
    const int line = std::clamp(row, 0, skins_.height() - 1);
    std::array<QRgb, CharacterSheetRects::kSkinWitnessCount> fromColors{};
    std::array<QRgb, CharacterSheetRects::kSkinWitnessCount> toColors{};
    for (int i = 0; i < CharacterSheetRects::kSkinWitnessCount; ++i) {
        fromColors[i] = skins_.pixel(i, 0) & CharacterSheetRects::kRgbMask;
        toColors[i] = skins_.pixel(i, line);
    }

    for (int y = 0; y < result.height(); ++y) {
        auto* rowPixels = reinterpret_cast<QRgb*>(result.scanLine(y));
        for (int x = 0; x < result.width(); ++x) {
            const QRgb pixel = rowPixels[x];
            if (qAlpha(pixel) != 255) {
                continue;
            }
            const QRgb rgb = pixel & CharacterSheetRects::kRgbMask;
            const auto match = std::find(fromColors.begin(), fromColors.end(), rgb);
            if (match != fromColors.end()) {
                rowPixels[x] = toColors[std::distance(fromColors.begin(), match)];
            }
        }
    }
    return result;
}
