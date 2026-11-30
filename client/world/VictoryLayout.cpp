#include "world/VictoryLayout.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/TomlConfigReader.h"

namespace world {

VictoryConfig::VictoryConfig(const std::string& path) {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        shell = ModalShellSpec(doc);

        const TomlConfigReader root(doc);
        const TomlConfigReader colorsTable = root.subtable("colors");
        colors.inkMuted = colorsTable.color("ink_muted");
        colors.stageBg = colorsTable.color("stage_bg");
        colors.statBg = colorsTable.color("stat_bg");
        colors.sparkleGold = colorsTable.color("sparkle_gold");
        colors.sparkleCream = colorsTable.color("sparkle_cream");

        const TomlConfigReader textTable = root.subtable("text");
        text.title = textTable.nonEmptyString("title");
        text.subtitle = textTable.nonEmptyString("subtitle");
        text.daysSuffix = textTable.nonEmptyString("days_suffix");
        text.daySingular = textTable.nonEmptyString("day_singular");
        text.goldSuffix = textTable.nonEmptyString("gold_suffix");
        text.continueButton = textTable.nonEmptyString("continue_button");
        text.titleSize = textTable.positiveInt("title_size");
        text.subtitleSize = textTable.positiveInt("subtitle_size");
        text.titleHeight = textTable.positiveInt("title_height");
        text.subtitleHeight = textTable.positiveInt("subtitle_height");
        text.topPad = textTable.nonNegativeInt("top_pad");
        text.headerGap = textTable.nonNegativeInt("header_gap");

        const TomlConfigReader heroTable = root.subtable("hero");
        hero.stageSheet = heroTable.nonEmptyString("stage_sheet");
        hero.trophySheet = heroTable.nonEmptyString("trophy_sheet");
        hero.trophySize = heroTable.positiveSize("trophy_size");
        hero.stageGap = heroTable.nonNegativeInt("stage_gap");
        hero.stageHeight = heroTable.positiveInt("stage_height");
        hero.stageBorder = heroTable.nonNegativeInt("stage_border");
        hero.stagePad = heroTable.nonNegativeInt("stage_pad");
        hero.curtainPad = heroTable.nonNegativeInt("curtain_pad");
        hero.playerSize = heroTable.positiveSize("player_size");
        hero.playerGap = heroTable.nonNegativeInt("player_gap");
        hero.playerFootOffset = heroTable.nonNegativeInt("player_foot_offset");
        hero.bounceSpeed = heroTable.nonNegativeDouble("bounce_speed");
        hero.bouncePhaseStep = heroTable.nonNegativeDouble("bounce_phase_step");
        hero.bounceAmplitude = heroTable.nonNegativeDouble("bounce_amplitude");
        hero.sparkleSize = heroTable.positiveInt("sparkle_size");
        hero.sparkleThickness = heroTable.positiveInt("sparkle_thickness");
        hero.sparkleSpeed = heroTable.nonNegativeDouble("sparkle_speed");
        hero.sparklePhaseStep = heroTable.nonNegativeDouble("sparkle_phase_step");

        const std::map<std::string, VictorySparkleAnchor> anchorNames{
                {"left", VictorySparkleAnchor::Left},
                {"right", VictorySparkleAnchor::Right},
        };
        for (const TomlConfigReader& entry: heroTable.tableArray("sparkles")) {
            const std::string anchorKey = entry.nonEmptyString("anchor");
            const auto it = anchorNames.find(anchorKey);
            if (it == anchorNames.end()) {
                throw ConfigError(ConfigErrorKind::InvalidValue, entry.pathFor("anchor"));
            }
            const double yRatio = entry.nonNegativeDouble("y_ratio");
            if (yRatio > 1.0) {
                throw ConfigError(ConfigErrorKind::InvalidValue, entry.pathFor("y_ratio"));
            }
            hero.sparkles.push_back(VictorySparkleSpec{
                    it->second,
                    entry.signedInt("dx"),
                    yRatio,
                    entry.signedInt("dy"),
            });
        }

        const TomlConfigReader statsTable = root.subtable("stats");
        stats.topGap = statsTable.nonNegativeInt("top_gap");
        stats.boxSize = statsTable.positiveSize("box_size");
        stats.gap = statsTable.nonNegativeInt("gap");
        stats.border = statsTable.nonNegativeInt("border");
        stats.padX = statsTable.nonNegativeInt("pad_x");
        stats.iconGap = statsTable.nonNegativeInt("icon_gap");
        stats.daysSheet = statsTable.nonEmptyString("days_sheet");
        stats.daysIcon = statsTable.positiveSize("days_icon");
        stats.goldSheet = statsTable.nonEmptyString("gold_sheet");
        stats.goldIcon = statsTable.positiveSize("gold_icon");
        stats.textSize = statsTable.positiveInt("text_size");

        const TomlConfigReader btnTable = root.subtable("buttons");
        buttons.topGap = btnTable.nonNegativeInt("top_gap");
        buttons.bottomPad = btnTable.nonNegativeInt("bottom_pad");
        buttons.sheet = btnTable.nonEmptyString("sheet");
        buttons.size = btnTable.positiveSize("size");
        buttons.border = btnTable.nonNegativeInt("border");
        buttons.textSize = btnTable.positiveInt("text_size");

        const TomlConfigReader confTable = root.subtable("confetti");
        confetti.count = confTable.nonNegativeInt("count");
        confetti.minSpeed = confTable.positiveInt("min_speed");
        confetti.maxSpeed = confTable.positiveInt("max_speed");
        confetti.swayAmplitude = confTable.nonNegativeInt("sway_amplitude");
        confetti.swaySpeed = confTable.nonNegativeDouble("sway_speed");
        confetti.flutterMin = confTable.nonNegativeDouble("flutter_min");
        if (confetti.flutterMin > 1.0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, confTable.pathFor("flutter_min"));
        }
        confetti.flutterSpeed = confTable.nonNegativeDouble("flutter_speed");
        confetti.minDrawnWidth = confTable.positiveInt("min_drawn_width");
        confetti.minSize = confTable.positiveInt("min_size");
        confetti.maxSize = confTable.positiveInt("max_size");
        if (confetti.maxSpeed < confetti.minSpeed) {
            throw ConfigError(ConfigErrorKind::InvalidValue, confTable.pathFor("max_speed"));
        }
        if (confetti.maxSize < confetti.minSize) {
            throw ConfigError(ConfigErrorKind::InvalidValue, confTable.pathFor("max_size"));
        }
        if (confTable.hasKey("palette")) {
            const std::vector<tomlcfg::TomlDocument> entries =
                    confTable.document().getTableArray("palette");
            const std::string palettePath = confTable.pathFor("palette");
            for (std::size_t i = 0; i < entries.size(); ++i) {
                const TomlConfigReader entry(entries[i],
                                             palettePath + "[" + std::to_string(i) + "]");
                confetti.palette.push_back(entry.color("rgba"));
            }
        }
        if (confetti.count > 0 && confetti.palette.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, confTable.pathFor("palette"));
        }
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

std::string VictoryConfig::formatDays(const int dayNumber) const {
    return std::to_string(dayNumber) + (dayNumber == 1 ? text.daySingular : text.daysSuffix);
}

std::string VictoryConfig::formatGold(const int gold) const {
    return std::to_string(gold) + text.goldSuffix;
}

VictoryLayout::VictoryLayout(const int screenW, const int screenH, const VictoryConfig& config):
        config_(config),
        shell_(screenW, screenH, config.shell),
        trophySize_(config.hero.trophySize),
        playerSize_(config.hero.playerSize),
        playerGap_(config.hero.playerGap),
        playerFootOffset_(config.hero.playerFootOffset),
        stagePad_(config.hero.stagePad),
        curtainPad_(config.hero.curtainPad),
        sparkles_(config.hero.sparkles),
        sparkleBaseX_{
                {VictorySparkleAnchor::Left, [](const PixelBox& box) { return box.x; }},
                {VictorySparkleAnchor::Right,
                 [](const PixelBox& box) { return box.x + box.width; }},
        } {
    const PixelBox bg = shell_.backgroundBox();
    const int contentX = bg.x + config.shell.framePad;
    const int contentW = std::max(1, bg.width - 2 * config.shell.framePad);

    int cursorY = bg.y + config.text.topPad;
    titleBox_ = PixelBox{contentX, cursorY, contentW, config.text.titleHeight};
    cursorY += config.text.titleHeight + config.text.headerGap;

    subtitleBox_ = PixelBox{contentX, cursorY, contentW, config.text.subtitleHeight};
    cursorY += config.text.subtitleHeight + config.hero.stageGap;

    stageBox_ = PixelBox{contentX, cursorY, contentW, config.hero.stageHeight};
    cursorY += config.hero.stageHeight + config.stats.topGap;

    const int statsTotalW = 2 * config.stats.boxSize.width + config.stats.gap;
    const int statsStartX = bg.x + (bg.width - statsTotalW) / 2;
    daysBox_ =
            PixelBox{statsStartX, cursorY, config.stats.boxSize.width, config.stats.boxSize.height};
    goldBox_ = PixelBox{statsStartX + config.stats.boxSize.width + config.stats.gap, cursorY,
                        config.stats.boxSize.width, config.stats.boxSize.height};
    cursorY += config.stats.boxSize.height + config.buttons.topGap;

    const int buttonX = bg.x + (bg.width - config.buttons.size.width) / 2;
    const int minButtonY = daysBox_.y + daysBox_.height;
    const int maxButtonY = bg.y + bg.height - config.buttons.bottomPad - config.buttons.size.height;
    const int buttonY = std::max(minButtonY, std::min(cursorY, maxButtonY));
    continueButtonBox_ =
            PixelBox{buttonX, buttonY, config.buttons.size.width, config.buttons.size.height};
}

const ModalShellLayout& VictoryLayout::shell() const { return shell_; }

const PixelBox& VictoryLayout::titleBox() const { return titleBox_; }

const PixelBox& VictoryLayout::subtitleBox() const { return subtitleBox_; }

const PixelBox& VictoryLayout::stageBox() const { return stageBox_; }

VictoryHeroArrangement VictoryLayout::heroArrangement(const std::size_t playerCount) const {
    VictoryHeroArrangement result;
    const int baselineY = stageBox_.y + stageBox_.height - stagePad_;
    const int count = static_cast<int>(playerCount);
    const int leftCount = (count + 1) / 2;
    const int availableW = std::max(1, stageBox_.width - 2 * curtainPad_);
    const int bodiesW = count * playerSize_.width + trophySize_.width;
    const int gap = (count == 0) ? 0 : std::min(playerGap_, (availableW - bodiesW) / count);
    const int totalW = bodiesW + count * gap;

    int cursorX = stageBox_.x + (stageBox_.width - totalW) / 2;
    result.players.reserve(playerCount);
    for (int slot = 0; slot <= count; ++slot) {
        if (slot == leftCount) {
            result.trophy = PixelBox{cursorX, baselineY - trophySize_.height, trophySize_.width,
                                     trophySize_.height};
            cursorX += trophySize_.width + gap;
            continue;
        }
        result.players.push_back(PixelBox{cursorX,
                                          baselineY - playerSize_.height + playerFootOffset_,
                                          playerSize_.width, playerSize_.height});
        cursorX += playerSize_.width + gap;
    }
    return result;
}

std::vector<PixelPoint> VictoryLayout::sparkleCenters(const PixelBox& trophyBox) const {
    std::vector<PixelPoint> centers;
    centers.reserve(sparkles_.size());
    for (const VictorySparkleSpec& sparkle: sparkles_) {
        const int baseX = sparkleBaseX_.at(sparkle.anchor)(trophyBox);
        const int yOffset = static_cast<int>(
                std::lround(static_cast<double>(trophyBox.height) * sparkle.yRatio));
        centers.push_back(PixelPoint{
                baseX + sparkle.dx,
                trophyBox.y + yOffset + sparkle.dy,
        });
    }
    return centers;
}

const PixelBox& VictoryLayout::daysBox() const { return daysBox_; }

const PixelBox& VictoryLayout::goldBox() const { return goldBox_; }

const PixelBox& VictoryLayout::continueButtonBox() const { return continueButtonBox_; }

bool VictoryLayout::hitsContinue(const int x, const int y) const {
    return continueButtonBox_.contains(x, y);
}

VictoryStatBoxes VictoryLayout::statBoxes(const PixelBox& box, const PixelSize& iconSize) const {
    const VictoryStatsSpec& stats = config_.stats;
    VictoryStatBoxes boxes;
    boxes.icon = PixelBox{box.x + stats.padX, box.y + (box.height - iconSize.height) / 2,
                          iconSize.width, iconSize.height};
    const int textX = boxes.icon.x + iconSize.width + stats.iconGap;
    const int textW = std::max(1, box.x + box.width - stats.padX - textX);
    boxes.text = PixelBox{textX, box.y, textW, box.height};
    return boxes;
}

int VictoryLayout::heroBounce(const int animationTick, const std::size_t index) const {
    const VictoryHeroSpec& hero = config_.hero;
    const double wave = std::sin(animationTick * hero.bounceSpeed +
                                 static_cast<double>(index) * hero.bouncePhaseStep);
    return std::abs(static_cast<int>(std::lround(wave * hero.bounceAmplitude)));
}

std::optional<VictorySparkleBars> VictoryLayout::sparkleBars(const PixelPoint& center,
                                                             const std::size_t index,
                                                             const int animationTick) const {
    const VictoryHeroSpec& hero = config_.hero;
    const double pulse = 0.5 + 0.5 * std::sin(animationTick * hero.sparkleSpeed +
                                              static_cast<double>(index) * hero.sparklePhaseStep);
    const int arm = static_cast<int>(std::lround(pulse * hero.sparkleSize));
    if (arm <= 0) {
        return std::nullopt;
    }
    const int thickness = hero.sparkleThickness;
    VictorySparkleBars bars;
    bars.horizontal =
            PixelBox{center.x - arm, center.y - thickness / 2, arm * 2 + thickness, thickness};
    bars.vertical =
            PixelBox{center.x - thickness / 2, center.y - arm, thickness, arm * 2 + thickness};
    bars.core = PixelBox{center.x - thickness / 2, center.y - thickness / 2, thickness, thickness};
    return bars;
}

PixelBox VictoryLayout::confettiBox(const int x, const int y, const int size,
                                    const double phase) const {
    const VictoryConfettiSpec& confetti = config_.confetti;
    const double flutter =
            confetti.flutterMin +
            (1.0 - confetti.flutterMin) * std::abs(std::cos(phase * confetti.flutterSpeed));
    const int width =
            std::max(confetti.minDrawnWidth, static_cast<int>(std::lround(size * flutter)));
    return PixelBox{x, y, width, size};
}

}  // namespace world
