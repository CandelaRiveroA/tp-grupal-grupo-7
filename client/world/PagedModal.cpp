#include "world/PagedModal.h"

#include <algorithm>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/TomlConfigReader.h"

namespace world {

ModalShellSpec::ModalShellSpec() = default;

ModalShellSpec::ModalShellSpec(const tomlcfg::TomlDocument& doc):
        ModalShellSpec(TomlConfigReader(doc)) {}

ModalShellSpec::ModalShellSpec(const TomlConfigReader& root) {
    const TomlConfigReader panel = root.subtable("panel");
    widthFraction = panel.fraction("width_fraction");
    heightFraction = panel.fraction("height_fraction");
    const PixelSize minSize = panel.positiveSize("min_size");
    minWidth = minSize.width;
    minHeight = minSize.height;
    if (panel.hasKey("max_size")) {
        const PixelSize maxSize = panel.positiveSize("max_size");
        maxWidth = maxSize.width;
        maxHeight = maxSize.height;
        if (maxWidth < minWidth || maxHeight < minHeight) {
            throw ConfigError(ConfigErrorKind::InvalidValue, panel.pathFor("max_size"));
        }
    }
    framePad = panel.nonNegativeInt("frame_pad");
    bgInset = panel.nonNegativeInt("bg_inset");

    const TomlConfigReader colors = root.subtable("colors");
    backdropColor = colors.color("backdrop");
    parchmentColor = colors.color("parchment");
    woodBorderColor = colors.color("wood_border");
    inkColor = colors.color("ink");
}

PagedModalSpec::PagedModalSpec() = default;

PagedModalSpec::PagedModalSpec(const tomlcfg::TomlDocument& doc): shell(doc) {
    const TomlConfigReader root(doc);
    const TomlConfigReader arrows = root.subtable("arrows");
    const PixelSize arrowSize = arrows.positiveSize("size");
    arrowWidth = arrowSize.width;
    arrowHeight = arrowSize.height;
    arrowMargin = arrows.nonNegativeInt("margin");
    arrowGap = arrows.nonNegativeInt("gap");
    arrowLeftSheet = arrows.nonEmptyString("left_sheet");
    arrowRightSheet = arrows.nonEmptyString("right_sheet");
    arrowLeftFallback = arrows.nonEmptyString("left_fallback");
    arrowRightFallback = arrows.nonEmptyString("right_fallback");
    arrowFontSize = arrows.positiveInt("font_size");
}

ModalShellLayout::ModalShellLayout(const int screenW, const int screenH,
                                   const ModalShellSpec& spec):
        bgInset_(spec.bgInset) {
    int panelW = std::max(spec.minWidth,
                          static_cast<int>(static_cast<double>(screenW) * spec.widthFraction));
    int panelH = std::max(spec.minHeight,
                          static_cast<int>(static_cast<double>(screenH) * spec.heightFraction));
    if (spec.maxWidth > 0) {
        panelW = std::min(panelW, spec.maxWidth);
    }
    if (spec.maxHeight > 0) {
        panelH = std::min(panelH, spec.maxHeight);
    }
    center(screenW, screenH, panelW, panelH);
}

ModalShellLayout::ModalShellLayout(const int screenW, const int screenH, const ModalShellSpec& spec,
                                   const PixelSize& content):
        bgInset_(spec.bgInset) {
    int maxW = static_cast<int>(static_cast<double>(screenW) * spec.widthFraction);
    int maxH = static_cast<int>(static_cast<double>(screenH) * spec.heightFraction);
    if (spec.maxWidth > 0) {
        maxW = std::min(maxW, spec.maxWidth);
    }
    if (spec.maxHeight > 0) {
        maxH = std::min(maxH, spec.maxHeight);
    }
    center(screenW, screenH, std::max(spec.minWidth, std::min(content.width, maxW)),
           std::max(spec.minHeight, std::min(content.height, maxH)));
}

void ModalShellLayout::center(const int screenW, const int screenH, const int panelW,
                              const int panelH) {
    panel_ = PixelBox{
            (screenW - panelW) / 2,
            (screenH - panelH) / 2,
            panelW,
            panelH,
    };
}

const PixelBox& ModalShellLayout::panel() const { return panel_; }

PixelBox ModalShellLayout::backgroundBox() const { return panel_.inset(bgInset_); }

PagedModalLayout::PagedModalLayout(const int screenW, const int screenH, const PagedModalSpec& spec,
                                   const int contentTopOffset, const int contentBottomMargin):
        ModalShellLayout(screenW, screenH, spec.shell) {
    const PixelBox& box = panel();
    const int contentTop = box.y + contentTopOffset;
    const int contentBottom = box.y + box.height - contentBottomMargin;
    const int contentH = std::max(1, contentBottom - contentTop);
    const int arrowY = contentTop + (contentH - spec.arrowHeight) / 2;

    leftArrowRect_ = PixelBox{
            box.x + spec.arrowMargin,
            arrowY,
            spec.arrowWidth,
            spec.arrowHeight,
    };
    rightArrowRect_ = PixelBox{
            box.x + box.width - spec.arrowMargin - spec.arrowWidth,
            arrowY,
            spec.arrowWidth,
            spec.arrowHeight,
    };

    const int innerLeft = leftArrowRect_.x + leftArrowRect_.width + spec.arrowGap;
    const int innerRight = rightArrowRect_.x - spec.arrowGap;
    innerContentRect_ = PixelBox{
            innerLeft,
            contentTop,
            std::max(1, innerRight - innerLeft),
            contentH,
    };
}

const PixelBox& PagedModalLayout::leftArrowRect() const { return leftArrowRect_; }

const PixelBox& PagedModalLayout::rightArrowRect() const { return rightArrowRect_; }

const PixelBox& PagedModalLayout::innerContentRect() const { return innerContentRect_; }

bool PagedModalLayout::hitsLeftArrow(const int x, const int y) const {
    return leftArrowRect_.contains(x, y);
}

bool PagedModalLayout::hitsRightArrow(const int x, const int y) const {
    return rightArrowRect_.contains(x, y);
}

bool PagedModalLayout::hitsAnyArrow(const int x, const int y) const {
    return hitsLeftArrow(x, y) || hitsRightArrow(x, y);
}

}  // namespace world
