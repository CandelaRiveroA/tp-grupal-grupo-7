#pragma once

#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "game/LocalWorldView.h"
#include "game/VictoryPopupState.h"
#include "sdl/render/ModalShellPainter.h"
#include "world/ScenePixelMapper.h"
#include "world/VictoryLayout.h"

namespace sdl {

class PanelPainter;
class PlayerAppearancePainter;
class SdlContext;
class TextRenderer;

// Pinta el modal festivo de finalización: marco pergamino/madera, trofeo
// dorado, personajes celebrando, stats (días/oro), botones y confeti.
class VictoryPopupPainter {
public:
    VictoryPopupPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                        const PlayerAppearancePainter& appearancePainter,
                        const world::VictoryConfig& config);

    void draw(const game::VictoryPopupState& state, const game::LocalWorldView& view, int screenW,
              int screenH);

private:
    void drawHeroStage(const world::VictoryLayout& layout, const game::VictoryPopupState& state);
    void drawSparkles(const world::VictoryLayout& layout, const world::PixelBox& anchor,
                      int animationTick);
    void drawStatBox(const world::VictoryLayout& layout, const world::PixelBox& box,
                     std::optional<SDL2pp::Texture>& icon, const world::PixelSize& iconSize,
                     const std::string& label) const;
    void drawButton(const world::PixelBox& box, const std::string& label);
    void drawConfetti(const world::VictoryLayout& layout,
                      const game::VictoryPopupState& state) const;

    TextRenderer& text_;
    const PlayerAppearancePainter& appearancePainter_;
    const world::VictoryConfig& config_;
    ModalShellPainter modalPainter_;
    std::optional<SDL2pp::Texture> stageTex_;
    std::optional<SDL2pp::Texture> trophyTex_;
    std::optional<SDL2pp::Texture> daysIconTex_;
    std::optional<SDL2pp::Texture> goldIconTex_;
    std::optional<SDL2pp::Texture> buttonTex_;
};

}  // namespace sdl
