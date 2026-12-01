#pragma once

#include <map>
#include <string>

#include "sdl/render/SheetCache.h"
#include "world/AnchorLayout.h"
#include "world/HudOverlayCatalog.h"
#include "world/PixelBox.h"

namespace sdl {
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace sdl {

class HudOverlayPainter {
public:
    HudOverlayPainter(SdlContext& context, TextRenderer& text,
                      const world::HudOverlayCatalog& catalog);

    void draw(const std::map<std::string, double>& fillValues = {}, double intensity = 1.0);

    void drawLabels(const std::map<std::string, int>& values);

private:
    void fillVeil(const world::HudOverlay& overlay, double intensity);
    void fillAlpha(const world::HudOverlay& overlay, double intensity);
    void fillMultiply(const world::HudOverlay& overlay, double intensity);

    void drawFill(const world::HudOverlay& overlay, const world::PixelBox& shell,
                  const std::map<std::string, double>& values);

    using VeilFill = void (HudOverlayPainter::*)(const world::HudOverlay&, double);

    SdlContext& context_;
    TextRenderer& text_;
    world::HudOverlayCatalog catalog_;
    world::AnchorLayout anchors_;
    SheetCache sheets_;
    std::map<world::BlendMode, VeilFill> veilFills_;
};

}  // namespace sdl
