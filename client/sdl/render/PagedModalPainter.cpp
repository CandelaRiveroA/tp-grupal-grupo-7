#include "sdl/render/PagedModalPainter.h"

#include "core/Constants.h"
#include "sdl/context/SdlContext.h"
#include "sdl/render/TextRenderer.h"

namespace sdl {

PagedModalPainter::PagedModalPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                                     const world::PagedModalSpec& spec):
        text_(text),
        spec_(spec),
        shell_(context, panel, spec.shell),
        leftArrowTex_(spec_.arrowLeftSheet.empty() ?
                              std::nullopt :
                              context.tryLoadTexture(core::assetPath(spec_.arrowLeftSheet))),
        rightArrowTex_(spec_.arrowRightSheet.empty() ?
                               std::nullopt :
                               context.tryLoadTexture(core::assetPath(spec_.arrowRightSheet))) {}

void PagedModalPainter::drawShell(const world::ModalShellLayout& layout, const int screenW,
                                  const int screenH) {
    shell_.drawShell(layout, screenW, screenH);
}

void PagedModalPainter::drawArrows(const world::PagedModalLayout& layout) {
    drawArrow(leftArrowTex_, spec_.arrowLeftFallback, layout.leftArrowRect());
    drawArrow(rightArrowTex_, spec_.arrowRightFallback, layout.rightArrowRect());
}

void PagedModalPainter::fillRect(const world::PixelBox& box, const world::Color& color) const {
    shell_.fillRect(box, color);
}

void PagedModalPainter::drawBorderedBox(const world::PixelBox& box, const world::Color& fill,
                                        const world::Color& border, const int borderPx) const {
    shell_.drawBorderedBox(box, fill, border, borderPx);
}

void PagedModalPainter::drawTexture(SDL2pp::Texture& texture, const world::PixelBox& box) const {
    shell_.drawTexture(texture, box);
}

void PagedModalPainter::drawArrow(std::optional<SDL2pp::Texture>& texture,
                                  const std::string& fallbackText, const world::PixelBox& box) {
    if (texture.has_value()) {
        shell_.drawTexture(*texture, box);
        return;
    }
    text_.draw(fallbackText, box, spec_.shell.inkColor, spec_.arrowFontSize, true);
}

}  // namespace sdl
