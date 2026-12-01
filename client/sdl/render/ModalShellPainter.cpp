#include "sdl/render/ModalShellPainter.h"

#include "sdl/context/SdlContext.h"
#include "sdl/render/PanelPainter.h"

namespace sdl {

ModalShellPainter::ModalShellPainter(SdlContext& context, PanelPainter& panel,
                                     const world::ModalShellSpec& spec):
        context_(context), panel_(panel), spec_(spec) {}

void ModalShellPainter::drawShell(const world::ModalShellLayout& layout, const int screenW,
                                  const int screenH) {
    context_.fillRect(SDL2pp::Rect(0, 0, screenW, screenH),
                      context_.toSdlColor(spec_.backdropColor));
    fillRect(layout.backgroundBox(), spec_.parchmentColor);
    // drawPanel(0, 0) dibuja el marco de madera sin grilla de slots.
    panel_.drawPanel(layout.panel(), 0, 0);
}

void ModalShellPainter::fillRect(const world::PixelBox& box, const world::Color& color) const {
    context_.fillRect(toSdlRect(box), context_.toSdlColor(color));
}

void ModalShellPainter::drawBorderedBox(const world::PixelBox& box, const world::Color& fill,
                                        const world::Color& border, const int borderPx) const {
    if (borderPx > 0) {
        fillRect(box, border);
    }
    const world::PixelBox inner = box.inset(borderPx);
    if (inner.width > 0 && inner.height > 0) {
        fillRect(inner, fill);
    }
}

void ModalShellPainter::drawTexture(SDL2pp::Texture& texture, const world::PixelBox& box) const {
    context_.drawTexture(texture, SDL2pp::Rect(0, 0, texture.GetWidth(), texture.GetHeight()),
                         toSdlRect(box));
}

SDL2pp::Rect ModalShellPainter::toSdlRect(const world::PixelBox& box) const {
    return SDL2pp::Rect(box.x, box.y, box.width, box.height);
}

}  // namespace sdl
