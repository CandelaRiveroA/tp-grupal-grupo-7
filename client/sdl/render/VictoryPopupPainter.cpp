#include "sdl/render/VictoryPopupPainter.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/Constants.h"
#include "sdl/context/SdlContext.h"
#include "sdl/render/PlayerAppearancePainter.h"
#include "sdl/render/TextRenderer.h"

namespace sdl {

VictoryPopupPainter::VictoryPopupPainter(
	SdlContext& context, InventoryHud& inventoryHud, TextRenderer& text,
	const PlayerAppearancePainter& appearancePainter,
	const world::VictoryConfig& config)
	: text_(text)
	, appearancePainter_(appearancePainter)
	, config_(config)
	, modalPainter_(context, inventoryHud, config_.shell)
	, stageTex_(context.tryLoadTexture(
		  core::assetPath(config_.hero.stageSheet)))
	, trophyTex_(context.tryLoadTexture(
		  core::assetPath(config_.hero.trophySheet)))
	, daysIconTex_(context.tryLoadTexture(
		  core::assetPath(config_.stats.daysSheet)))
	, goldIconTex_(context.tryLoadTexture(
		  core::assetPath(config_.stats.goldSheet)))
	, buttonTex_(context.tryLoadTexture(
		  core::assetPath(config_.buttons.sheet))) {}

void VictoryPopupPainter::draw(const game::VictoryPopupState& state,
			       const game::LocalWorldView& view,
			       const int screenW, const int screenH) {
	const world::VictoryLayout layout(screenW, screenH, config_);

	modalPainter_.drawShell(layout.shell(), screenW, screenH);
	text_.draw(config_.text.title, layout.titleBox(), config_.shell.inkColor,
		   config_.text.titleSize, true);
	text_.draw(config_.text.subtitle, layout.subtitleBox(),
		   config_.colors.inkMuted, config_.text.subtitleSize);

	drawHeroStage(layout, state);

	drawStatBox(layout.daysBox(), daysIconTex_, config_.stats.daysIcon,
		    config_.formatDays(view.dayNumber));
	drawStatBox(layout.goldBox(), goldIconTex_, config_.stats.goldIcon,
		    config_.formatGold(view.gold));

	drawButton(layout.continueButtonBox(), config_.text.continueButton);
	drawButton(layout.lobbyButtonBox(), config_.text.lobbyButton);

	drawConfetti(state);
}

void VictoryPopupPainter::drawHeroStage(const world::VictoryLayout& layout,
					const game::VictoryPopupState& state) {
	modalPainter_.drawBorderedBox(layout.stageBox(), config_.colors.stageBg,
				      config_.shell.woodBorderColor,
				      config_.hero.stageBorder);
	if (stageTex_.has_value()) {
		modalPainter_.drawTexture(
			*stageTex_,
			layout.stageBox().inset(config_.hero.stageBorder));
	}

	const std::vector<CharacterAppearance>& players = state.players();
	const world::VictoryHeroArrangement hero =
		layout.heroArrangement(players.size());

	for (std::size_t i = 0; i < players.size() && i < hero.players.size();
	     ++i) {
		const int bounce = static_cast<int>(std::lround(
			std::sin(state.animationTick() *
					 config_.hero.bounceSpeed +
				 static_cast<double>(i) *
					 config_.hero.bouncePhaseStep) *
			config_.hero.bounceAmplitude));
		const world::PixelBox& slot = hero.players[i];
		appearancePainter_.drawBody(
			players[i],
			SDL2pp::Rect(slot.x, slot.y - std::abs(bounce),
				     slot.width, slot.height));
	}

	if (trophyTex_.has_value()) {
		modalPainter_.drawTexture(*trophyTex_, hero.trophy);
	}
	drawSparkles(layout, hero.trophy, state.animationTick());
}

void VictoryPopupPainter::drawSparkles(const world::VictoryLayout& layout,
				       const world::PixelBox& anchor,
				       const int animationTick) {
	const std::vector<world::PixelPoint> centers =
		layout.sparkleCenters(anchor);
	const world::Color& gold = config_.colors.sparkleGold;
	const world::Color& cream = config_.colors.sparkleCream;
	const int maxArm = config_.hero.sparkleSize;
	const int thickness = config_.hero.sparkleThickness;

	for (std::size_t i = 0; i < centers.size(); ++i) {
		const double pulse =
			0.5 +
			0.5 * std::sin(animationTick *
					       config_.hero.sparkleSpeed +
				       static_cast<double>(i) *
					       config_.hero.sparklePhaseStep);
		const int arm = static_cast<int>(std::lround(pulse * maxArm));
		if (arm <= 0) {
			continue;
		}
		const int cx = centers[i].x;
		const int cy = centers[i].y;
		modalPainter_.fillRect(
			world::PixelBox{cx - arm, cy - thickness / 2,
					arm * 2 + thickness, thickness},
			gold);
		modalPainter_.fillRect(
			world::PixelBox{cx - thickness / 2, cy - arm, thickness,
					arm * 2 + thickness},
			gold);
		modalPainter_.fillRect(
			world::PixelBox{cx - thickness / 2, cy - thickness / 2,
					thickness, thickness},
			cream);
	}
}

void VictoryPopupPainter::drawStatBox(const world::PixelBox& box,
				      std::optional<SDL2pp::Texture>& icon,
				      const world::PixelSize& iconSize,
				      const std::string& label) const {
	modalPainter_.drawBorderedBox(box, config_.colors.statBg,
				      config_.shell.woodBorderColor,
				      config_.stats.border);
	const int iconX = box.x + config_.stats.padX;
	const int iconY = box.y + (box.height - iconSize.height) / 2;
	if (icon.has_value()) {
		modalPainter_.drawTexture(
			*icon,
			world::PixelBox{iconX, iconY, iconSize.width,
					iconSize.height});
	}
	const int textX = iconX + iconSize.width + config_.stats.iconGap;
	const int textW = std::max(1, box.x + box.width - config_.stats.padX -
					      textX);
	text_.drawLeft(label, world::PixelBox{textX, box.y, textW, box.height},
		       config_.shell.inkColor, config_.stats.textSize, true);
}

void VictoryPopupPainter::drawButton(const world::PixelBox& box,
				     const std::string& label) {
	if (buttonTex_.has_value()) {
		modalPainter_.drawTexture(*buttonTex_, box);
	} else {
		modalPainter_.drawBorderedBox(box, config_.colors.stageBg,
					      config_.shell.woodBorderColor,
					      config_.buttons.border);
	}
	text_.draw(label, box, config_.shell.inkColor,
		   config_.buttons.textSize, false);
}

void VictoryPopupPainter::drawConfetti(
	const game::VictoryPopupState& state) const {
	if (config_.confetti.palette.empty()) {
		return;
	}
	const double flutterRange = 1.0 - config_.confetti.flutterMin;
	for (const game::ConfettiParticle& particle : state.particles()) {
		const double flutter =
			config_.confetti.flutterMin +
			flutterRange *
				std::abs(std::cos(
					particle.phase *
					config_.confetti.flutterSpeed));
		const int drawnW = std::max(
			config_.confetti.minDrawnWidth,
			static_cast<int>(std::lround(particle.size * flutter)));
		const world::Color& color =
			config_.confetti.palette[particle.colorIndex %
						 config_.confetti.palette.size()];
		modalPainter_.fillRect(
			world::PixelBox{particle.x, particle.y, drawnW,
					particle.size},
			color);
	}
}

}  // namespace sdl
