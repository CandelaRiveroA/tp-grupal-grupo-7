#include "sdl/render/VictoryPopupPainter.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/Constants.h"
#include "sdl/context/SdlContext.h"
#include "sdl/render/PlayerAppearancePainter.h"
#include "sdl/render/TextRenderer.h"

namespace sdl {

VictoryPopupPainter::VictoryPopupPainter(SdlContext& context, PanelPainter& panel,
                                         TextRenderer& text,
                                         const PlayerAppearancePainter& appearancePainter,
                                         const world::VictoryConfig& config):
        text_(text),
        appearancePainter_(appearancePainter),
        config_(config),
        modalPainter_(context, panel, config_.shell),
        stageTex_(context.tryLoadTexture(core::assetPath(config_.hero.stageSheet))),
        trophyTex_(context.tryLoadTexture(core::assetPath(config_.hero.trophySheet))),
        daysIconTex_(context.tryLoadTexture(core::assetPath(config_.stats.daysSheet))),
        goldIconTex_(context.tryLoadTexture(core::assetPath(config_.stats.goldSheet))),
        buttonTex_(context.tryLoadTexture(core::assetPath(config_.buttons.sheet))) {}

void VictoryPopupPainter::draw(const game::VictoryPopupState& state,
                               const game::LocalWorldView& view, const int screenW,
                               const int screenH) {
    const world::VictoryLayout layout(screenW, screenH, config_);

    modalPainter_.drawShell(layout.shell(), screenW, screenH);
    text_.draw(config_.text.title, layout.titleBox(), config_.shell.inkColor,
               config_.text.titleSize, true);
    text_.draw(config_.text.subtitle, layout.subtitleBox(), config_.colors.inkMuted,
               config_.text.subtitleSize);

    drawHeroStage(layout, state);

    drawStatBox(layout, layout.daysBox(), daysIconTex_, config_.stats.daysIcon,
                config_.formatDays(view.dayNumber));
    drawStatBox(layout, layout.goldBox(), goldIconTex_, config_.stats.goldIcon,
                config_.formatGold(view.gold));

    drawButton(layout.continueButtonBox(), config_.text.continueButton);

    drawConfetti(layout, state);
}

void VictoryPopupPainter::drawHeroStage(const world::VictoryLayout& layout,
                                        const game::VictoryPopupState& state) {
    modalPainter_.drawBorderedBox(layout.stageBox(), config_.colors.stageBg,
                                  config_.shell.woodBorderColor, config_.hero.stageBorder);
    if (stageTex_.has_value()) {
        modalPainter_.drawTexture(*stageTex_, layout.stageBox().inset(config_.hero.stageBorder));
    }

    const std::vector<CharacterAppearance>& players = state.players();
    const world::VictoryHeroArrangement hero = layout.heroArrangement(players.size());

    for (std::size_t i = 0; i < players.size() && i < hero.players.size(); ++i) {
        const int bounce = layout.heroBounce(state.animationTick(), i);
        const world::PixelBox& slot = hero.players[i];
        appearancePainter_.drawBody(players[i],
                                    SDL2pp::Rect(slot.x, slot.y - bounce, slot.width, slot.height));
    }

    if (trophyTex_.has_value()) {
        modalPainter_.drawTexture(*trophyTex_, hero.trophy);
    }
    drawSparkles(layout, hero.trophy, state.animationTick());
}

void VictoryPopupPainter::drawSparkles(const world::VictoryLayout& layout,
                                       const world::PixelBox& anchor, const int animationTick) {
    const std::vector<world::PixelPoint> centers = layout.sparkleCenters(anchor);
    for (std::size_t i = 0; i < centers.size(); ++i) {
        const std::optional<world::VictorySparkleBars> bars =
                layout.sparkleBars(centers[i], i, animationTick);
        if (!bars.has_value()) {
            continue;
        }
        modalPainter_.fillRect(bars->horizontal, config_.colors.sparkleGold);
        modalPainter_.fillRect(bars->vertical, config_.colors.sparkleGold);
        modalPainter_.fillRect(bars->core, config_.colors.sparkleCream);
    }
}

void VictoryPopupPainter::drawStatBox(const world::VictoryLayout& layout,
                                      const world::PixelBox& box,
                                      std::optional<SDL2pp::Texture>& icon,
                                      const world::PixelSize& iconSize,
                                      const std::string& label) const {
    modalPainter_.drawBorderedBox(box, config_.colors.statBg, config_.shell.woodBorderColor,
                                  config_.stats.border);
    const world::VictoryStatBoxes boxes = layout.statBoxes(box, iconSize);
    if (icon.has_value()) {
        modalPainter_.drawTexture(*icon, boxes.icon);
    }
    text_.drawLeft(label, boxes.text, config_.shell.inkColor, config_.stats.textSize, true);
}

void VictoryPopupPainter::drawButton(const world::PixelBox& box, const std::string& label) {
    if (buttonTex_.has_value()) {
        modalPainter_.drawTexture(*buttonTex_, box);
    } else {
        modalPainter_.drawBorderedBox(box, config_.colors.stageBg, config_.shell.woodBorderColor,
                                      config_.buttons.border);
    }
    text_.draw(label, box, config_.shell.inkColor, config_.buttons.textSize, false);
}

void VictoryPopupPainter::drawConfetti(const world::VictoryLayout& layout,
                                       const game::VictoryPopupState& state) const {
    if (config_.confetti.palette.empty()) {
        return;
    }
    for (const game::ConfettiParticle& particle: state.particles()) {
        const world::Color& color =
                config_.confetti.palette[particle.colorIndex % config_.confetti.palette.size()];
        modalPainter_.fillRect(
                layout.confettiBox(particle.x, particle.y, particle.size, particle.phase), color);
    }
}

}  // namespace sdl
