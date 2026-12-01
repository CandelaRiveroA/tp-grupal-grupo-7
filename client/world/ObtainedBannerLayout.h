#pragma once

#include "world/AnchorLayout.h"

namespace world {

struct BannerBox {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

class ObtainedBannerLayout {
public:
    ObtainedBannerLayout(int windowWidth, int windowHeight, int panelSide, int marginX,
                         int stackGap, int iconMargin, int iconOffsetX = 0, int iconOffsetY = 0);

    BannerBox panelBox(int stackIndex) const;

    BannerBox iconBox(const BannerBox& panel) const;

private:
    int windowWidth_;
    int windowHeight_;
    int panelSide_;
    int marginX_;
    int stackGap_;
    int iconMargin_;
    int iconOffsetX_;
    int iconOffsetY_;

    Anchor panelAnchor_;
};

}  // namespace world
