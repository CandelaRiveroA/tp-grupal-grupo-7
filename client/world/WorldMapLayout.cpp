#include "world/WorldMapLayout.h"

#include <algorithm>

namespace world {

WorldMapLayout::WorldMapLayout(const int screenW, const int screenH, const WorldMapConfig& config,
                               const PixelSize& mapTextureSize):
        modal_(screenW, screenH, config.modal,
               config.titleTopPad + config.titleHeight + config.mapTopGap,
               config.modal.shell.framePad),
        mapBorder_(config.mapBorder),
        pinSize_(config.pinSize),
        pinBorder_(config.pinBorder),
        pinLabelGap_(config.pinLabel.gap),
        pinLabelHeight_(config.pinLabel.height),
        pinLabelPadX_(config.pinLabel.padX) {
    const PixelBox& box = modal_.panel();
    titleBox_ = PixelBox{
            box.x + config.modal.shell.framePad,
            box.y + config.titleTopPad,
            box.width - 2 * config.modal.shell.framePad,
            config.titleHeight,
    };
    mapRect_ = modal_.innerContentRect().fitCentered(mapTextureSize);
}

const PagedModalLayout& WorldMapLayout::modal() const { return modal_; }

const PixelBox& WorldMapLayout::titleBox() const { return titleBox_; }

const PixelBox& WorldMapLayout::mapRect() const { return mapRect_; }

PixelBox WorldMapLayout::mapBorderBox() const { return mapRect_.outset(mapBorder_); }

PixelBox WorldMapLayout::pinOuterBox(const float normX, const float normY) const {
    const int centerX = mapRect_.x + static_cast<int>(normX * static_cast<float>(mapRect_.width));
    const int centerY = mapRect_.y + static_cast<int>(normY * static_cast<float>(mapRect_.height));
    return PixelBox{
            centerX - pinSize_ / 2,
            centerY - pinSize_ / 2,
            pinSize_,
            pinSize_,
    };
}

PixelBox WorldMapLayout::pinInnerBox(const PixelBox& outer) const {
    const PixelBox inner = outer.inset(pinBorder_);
    return PixelBox{
            inner.x,
            inner.y,
            std::max(1, inner.width),
            std::max(1, inner.height),
    };
}

PixelBox WorldMapLayout::pinLabelBox(const PixelBox& outer, const int textWidth) const {
    const int width = std::max(0, textWidth) + 2 * pinLabelPadX_;
    const int rawX = outer.x + (outer.width - width) / 2;
    const int maxX = std::max(mapRect_.x, mapRect_.x + mapRect_.width - width);
    const int x = std::clamp(rawX, mapRect_.x, maxX);

    int y = outer.y + outer.height + pinLabelGap_;
    if (y + pinLabelHeight_ > mapRect_.y + mapRect_.height) {
        y = outer.y - pinLabelGap_ - pinLabelHeight_;
    }
    const int maxY = std::max(mapRect_.y, mapRect_.y + mapRect_.height - pinLabelHeight_);
    y = std::clamp(y, mapRect_.y, maxY);

    return PixelBox{x, y, width, pinLabelHeight_};
}

bool WorldMapLayout::hitsSwitchArrow(const int x, const int y) const {
    return modal_.hitsAnyArrow(x, y);
}

}  // namespace world
