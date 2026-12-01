#pragma once

#include "sdl/render/SpriteDrawer.h"
#include "world/NpcCatalog.h"
#include "world/PixelBox.h"

namespace sdl {
class PanelPainter;
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace sdl {

class NpcPopupPainter {
public:
    NpcPopupPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                    SheetCache& sheets);

    void draw(const world::NpcDef& npc, int screenW, int screenH);

private:
    void drawPortrait(const world::NpcPortrait& portrait, const world::PixelBox& box);

    SdlContext& context_;
    PanelPainter& panel_;
    TextRenderer& text_;
    SpriteDrawer sprites_;
};

}  // namespace sdl
