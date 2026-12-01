#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "game/PopupState.h"
#include "sdl/render/ButtonPainter.h"
#include "world/InventoryLayout.h"
#include "world/PromptLayout.h"

namespace sdl {
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace sdl {

class PromptPainter {
public:
    PromptPainter(TextRenderer& text, const world::PromptLayout& layout, ButtonPainter& buttons);

    void draw(const game::PopupState& state, int hoveredOption, const world::PixelBox& panel);

private:
    using DrawMethod = void (PromptPainter::*)(const game::PopupState&, int,
                                               const world::PixelBox&);

    void drawQuestion(const game::PopupState& state, int hoveredOption,
                      const world::PixelBox& panel);
    void drawWaiting(const game::PopupState& state, int hoveredOption,
                     const world::PixelBox& panel);
    void drawNextDay(const game::PopupState& state, int hoveredOption,
                     const world::PixelBox& panel);
    void drawHidden(const game::PopupState& state, int hoveredOption, const world::PixelBox& panel);

    void drawButton(const std::string& name, const world::PixelBox& panel);

    std::string fillTokens(const std::string& text,
                           const std::vector<std::pair<std::string, std::string>>& tokens) const;

    std::map<game::PopupView, DrawMethod> drawMethods_;
    TextRenderer& text_;
    const world::PromptLayout& layout_;
    ButtonPainter& buttons_;
};

}  // namespace sdl
