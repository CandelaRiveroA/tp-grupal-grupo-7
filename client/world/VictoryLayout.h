#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "world/Color.h"
#include "world/PagedModal.h"
#include "world/PixelBox.h"
#include "world/ScenePixelMapper.h"

namespace world {

enum class VictorySparkleAnchor {
	Left,
	Right,
};

struct VictorySparkleSpec {
	VictorySparkleAnchor anchor = VictorySparkleAnchor::Left;
	int dx = 0;
	double yRatio = 0.0;
	int dy = 0;
};

struct VictoryColors {
	Color inkMuted{};
	Color stageBg{};
	Color statBg{};
	Color sparkleGold{};
	Color sparkleCream{};
};

struct VictoryTextSpec {
	std::string title;
	std::string subtitle;
	std::string daysSuffix;
	std::string daySingular;
	std::string goldSuffix;
	std::string continueButton;
	std::string lobbyButton;
	int titleSize = 0;
	int subtitleSize = 0;
	int titleHeight = 0;
	int subtitleHeight = 0;
	int topPad = 0;
	int headerGap = 0;
};

struct VictoryHeroSpec {
	std::string stageSheet;
	std::string trophySheet;
	PixelSize trophySize{};
	int stageGap = 0;
	int stageHeight = 0;
	int stageBorder = 0;
	int stagePad = 0;
	int curtainPad = 0;
	PixelSize playerSize{};
	int playerGap = 0;
	int playerFootOffset = 0;
	double bounceSpeed = 0.0;
	double bouncePhaseStep = 0.0;
	double bounceAmplitude = 0.0;
	int sparkleSize = 0;
	int sparkleThickness = 0;
	double sparkleSpeed = 0.0;
	double sparklePhaseStep = 0.0;
	std::vector<VictorySparkleSpec> sparkles;
};

struct VictoryStatsSpec {
	int topGap = 0;
	PixelSize boxSize{};
	int gap = 0;
	int border = 0;
	int padX = 0;
	int iconGap = 0;
	std::string daysSheet;
	PixelSize daysIcon{};
	std::string goldSheet;
	PixelSize goldIcon{};
	int textSize = 0;
};

struct VictoryButtonsSpec {
	int topGap = 0;
	int bottomPad = 0;
	std::string sheet;
	PixelSize size{};
	int gap = 0;
	int border = 0;
	int textSize = 0;
};

struct VictoryConfettiSpec {
	int count = 0;
	int minSpeed = 0;
	int maxSpeed = 0;
	int swayAmplitude = 0;
	double swaySpeed = 0.0;
	double flutterMin = 0.0;
	double flutterSpeed = 0.0;
	int minDrawnWidth = 1;
	int minSize = 0;
	int maxSize = 0;
	std::vector<Color> palette;
};

struct VictoryHeroArrangement {
	PixelBox trophy{};
	std::vector<PixelBox> players;
};

// Configuración visual pura del modal de finalización (cargada desde
// ui/victory.toml).
struct VictoryConfig {
	explicit VictoryConfig(const std::string& path);

	std::string formatDays(int dayNumber) const;
	std::string formatGold(int gold) const;

	ModalShellSpec shell;
	VictoryColors colors;
	VictoryTextSpec text;
	VictoryHeroSpec hero;
	VictoryStatsSpec stats;
	VictoryButtonsSpec buttons;
	VictoryConfettiSpec confetti;
};

// Geometría pura del modal de finalización para un tamaño de pantalla dado.
class VictoryLayout {
public:
	enum class Action {
		None,
		Continue,
		Lobby,
	};

	VictoryLayout(int screenW, int screenH, const VictoryConfig& config);

	const ModalShellLayout& shell() const;
	const PixelBox& titleBox() const;
	const PixelBox& subtitleBox() const;
	const PixelBox& stageBox() const;
	VictoryHeroArrangement heroArrangement(std::size_t playerCount) const;
	std::vector<PixelPoint> sparkleCenters(const PixelBox& trophyBox) const;
	const PixelBox& daysBox() const;
	const PixelBox& goldBox() const;
	const PixelBox& continueButtonBox() const;
	const PixelBox& lobbyButtonBox() const;

	Action actionAt(int x, int y) const;

private:
	ModalShellLayout shell_;
	PixelBox titleBox_{};
	PixelBox subtitleBox_{};
	PixelBox stageBox_{};
	PixelBox daysBox_{};
	PixelBox goldBox_{};
	PixelBox continueButtonBox_{};
	PixelBox lobbyButtonBox_{};
	PixelSize trophySize_{};
	PixelSize playerSize_{};
	int playerGap_ = 0;
	int playerFootOffset_ = 0;
	int stagePad_ = 0;
	int curtainPad_ = 0;
	std::vector<VictorySparkleSpec> sparkles_;
	std::map<VictorySparkleAnchor, std::function<int(const PixelBox&)>>
		sparkleBaseX_;
};

}  // namespace world
