#pragma once

#include <string>

#include "world/NameplateLayout.h"
#include "world/ScenePixelMapper.h"

namespace sdl {
class TextRenderer;
class Viewport;
}  // namespace sdl

namespace sdl {

class NameplatePainter {
public:
    NameplatePainter(TextRenderer& text, const world::NameplateLayout& layout);

    void draw(const std::string& name, const world::PixelRect& drawn, const Viewport& viewport,
              int hour);

private:
    TextRenderer& text_;
    world::NameplateLayout layout_;
};

}  // namespace sdl
