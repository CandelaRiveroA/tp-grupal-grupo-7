#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "world/AnchorLayout.h"
#include "world/Color.h"
#include "world/PixelBox.h"
#include "world/SpriteVisual.h"

namespace world {

enum class BlendMode {
    Alpha,
    Multiply,
};

struct HudFill {
    std::string value;
    std::string sheetImage;
    int cellWidth = 0;
    int cellHeight = 0;
    SheetRegion region;
    int cavityX = 0;
    int cavityY = 0;
    int cavityWidth = 0;
    int cavityHeight = 0;
};

struct HudOverlay {
    std::string sheetImage;
    int cellWidth = 0;
    int cellHeight = 0;
    SheetRegion region;
    Anchor anchor = Anchor::TopRight;
    int marginX = 0;
    int marginY = 0;
    int scale = 1;

    int alpha = 255;

    std::optional<Color> color = std::nullopt;

    BlendMode blend = BlendMode::Alpha;

    std::optional<HudFill> fill = std::nullopt;
};

struct HudTokenFormat {

    std::string source;
    int divisor = 1;
    int modulo = 0;
    int pad = 0;
    std::vector<std::string> names;
};

struct HudSlots {
    int count = 0;
    int x = 0;
    int width = 0;
};

struct HudSlotGlyph {
    PixelBox box;
    char glyph = '0';
};

struct HudLabel {
    std::string text;
    Anchor anchor = Anchor::TopRight;
    int marginX = 0;
    int marginY = 0;
    int boxWidth = 0;
    int boxHeight = 0;
    int fontSize = 0;

    bool bold = false;
    Color color = Color{0, 0, 0, 255};
    std::map<std::string, HudTokenFormat> tokens;
    std::optional<HudSlots> slotRow = std::nullopt;
};

class HudOverlayCatalog {
public:
    const std::vector<HudOverlay>& overlays() const;

    void add(const HudOverlay& overlay);

    const std::vector<HudLabel>& labels() const;

    void addLabel(const HudLabel& label);

    std::string textFor(const HudLabel& label, const std::map<std::string, int>& values) const;

    int alphaFor(const HudOverlay& overlay, double intensity) const;

    Color multiplyColorFor(const HudOverlay& overlay, double intensity) const;

private:
    std::optional<std::string> tokenText(const HudLabel& label, const std::string& token,
                                         const std::map<std::string, int>& values) const;

    std::vector<HudOverlay> overlays_;
    std::vector<HudLabel> labels_;
};

}  // namespace world
