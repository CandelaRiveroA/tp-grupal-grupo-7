#pragma once

#include <map>
#include <optional>
#include <string>

#include "world/PixelBox.h"

namespace world {

enum class Anchor {
    TopLeft,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight,
};

class AnchorLayout {
public:
    AnchorLayout();

    PixelBox box(Anchor anchor, int marginX, int marginY, int width, int height, int windowWidth,
                 int windowHeight) const;

    std::optional<Anchor> fromName(const std::string& name) const;

private:
    int leading(int windowLen, int boxLen, int margin) const;
    int centered(int windowLen, int boxLen, int margin) const;
    int trailing(int windowLen, int boxLen, int margin) const;

    using AxisPos = int (AnchorLayout::*)(int windowLen, int boxLen, int margin) const;
    struct AxisOps {
        AxisPos x;
        AxisPos y;
    };
    std::map<Anchor, AxisOps> ops_;

    std::map<std::string, Anchor> names_;
};

}  // namespace world
