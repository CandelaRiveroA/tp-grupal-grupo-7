#include "sdl/render/NpcPopupPainter.h"

#include "sdl/render/ModalShellPainter.h"
#include "sdl/render/TextRenderer.h"
#include "world/NpcPopupLayout.h"

namespace sdl {

NpcPopupPainter::NpcPopupPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                                 SheetCache& sheets):
        context_(context), panel_(panel), text_(text), sprites_(sheets) {}

void NpcPopupPainter::draw(const world::NpcDef& npc, const int screenW, const int screenH) {
    const world::NpcPopupStyle& style = npc.popup;
    const int textHeight =
            text_.wrappedHeight(npc.text, style.textSize, style.textWidth, style.lineGap);
    const world::NpcPopupLayout layout(screenW, screenH, style, textHeight);
    ModalShellPainter(context_, panel_, style.shell).drawShell(layout.shell(), screenW, screenH);
    drawPortrait(npc.portrait, layout.portraitBox());
    text_.drawLeftWrapped(npc.text, layout.textBox(), style.textColor, style.textSize,
                          style.lineGap);
}

void NpcPopupPainter::drawPortrait(const world::NpcPortrait& portrait, const world::PixelBox& box) {
    const world::FramedPortrait boxes = portrait.framedBoxes(portrait.fit(box));
    if (boxes.frame.has_value()) {
        const world::PortraitFrame& frame = *portrait.frame;
        sprites_.drawRegion(frame.sheet, world::PixelSize{frame.cellWidth, frame.cellHeight},
                            world::SheetRegion(world::SheetCell(0, 0), 1, 1), *boxes.frame);
    }
    sprites_.drawRegion(portrait.sheet, world::PixelSize{portrait.cellWidth, portrait.cellHeight},
                        world::SheetRegion(world::SheetCell(portrait.at.column, portrait.at.row),
                                           portrait.span.columns, portrait.span.rows),
                        boxes.portrait);
}

}  // namespace sdl
