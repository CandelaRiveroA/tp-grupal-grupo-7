#include "world/HudOverlayTomlReader.h"

#include <algorithm>
#include <array>
#include <utility>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/HudKeys.h"

namespace world {

HudOverlayTomlReader::HudOverlayTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

HudOverlayCatalog HudOverlayTomlReader::read() const {
    HudOverlayCatalog catalog;
    if (doc_.hasKey(kHudOverlays)) {
        for (const tomlcfg::TomlDocument& overlayDoc: doc_.getTableArray(kHudOverlays)) {
            catalog.add(readOverlay(overlayDoc));
        }
    }
    if (doc_.hasKey(kHudLabels)) {
        for (const tomlcfg::TomlDocument& labelDoc: doc_.getTableArray(kHudLabels)) {
            catalog.addLabel(readLabel(labelDoc));
        }
    }
    return catalog;
}

HudLabel HudOverlayTomlReader::readLabel(const tomlcfg::TomlDocument& labelDoc) const {
    HudLabel label;

    label.text = labelDoc.getString(kHudText);
    if (label.text.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudText);
    }

    label.anchor = readAnchor(labelDoc);

    if (labelDoc.hasKey(kHudMargin)) {
        const std::array<int, 2> margin = labelDoc.getIntArray<2>(kHudMargin);
        label.marginX = margin[0];
        label.marginY = margin[1];
    }

    const std::array<int, 2> box = labelDoc.getIntArray<2>(kHudBox);
    label.boxWidth = box[0];
    label.boxHeight = box[1];
    if (label.boxWidth <= 0 || label.boxHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudBox);
    }

    label.fontSize = labelDoc.getInt(kHudFontSize);
    if (label.fontSize <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudFontSize);
    }

    if (labelDoc.hasKey(kHudBold)) {
        label.bold = labelDoc.getBool(kHudBold);
    }

    const std::array<int, 4> color = labelDoc.getIntArray<4>(kHudColor);
    const bool invalid = std::any_of(color.begin(), color.end(), [](const int channel) {
        return channel < 0 || channel > kHudMaxAlpha;
    });
    if (invalid) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudColor);
    }
    label.color = Color{color[0], color[1], color[2], color[3]};

    if (labelDoc.hasKey(kHudTokens)) {
        const tomlcfg::TomlDocument tokens = labelDoc.getSubtable(kHudTokens);
        for (const std::string& name: labelDoc.subtableKeys(kHudTokens)) {
            label.tokens[name] = readToken(tokens.getSubtable(name));
        }
    }
    if (labelDoc.hasKey(kHudSlots)) {
        label.slotRow = readSlots(labelDoc.getSubtable(kHudSlots), label.boxWidth);
    }
    return label;
}

HudSlots HudOverlayTomlReader::readSlots(const tomlcfg::TomlDocument& slotsDoc,
                                         const int boxWidth) const {
    HudSlots hudSlots;
    hudSlots.count = slotsDoc.getInt(kHudSlotCount);
    if (hudSlots.count <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSlotCount);
    }
    hudSlots.x = slotsDoc.getInt(kHudSlotX);
    if (hudSlots.x < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSlotX);
    }
    hudSlots.width = slotsDoc.getInt(kHudSlotWidth);
    if (hudSlots.width <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSlotWidth);
    }
    if (hudSlots.x + hudSlots.count * hudSlots.width > boxWidth) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSlots);
    }
    return hudSlots;
}

HudTokenFormat HudOverlayTomlReader::readToken(const tomlcfg::TomlDocument& tokenDoc) const {
    HudTokenFormat format;
    if (tokenDoc.hasKey(kHudSource)) {
        format.source = tokenDoc.getString(kHudSource);
    }
    if (tokenDoc.hasKey(kHudDivisor)) {
        format.divisor = tokenDoc.getInt(kHudDivisor);
        if (format.divisor <= 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kHudDivisor);
        }
    }
    if (tokenDoc.hasKey(kHudModulo)) {
        format.modulo = tokenDoc.getInt(kHudModulo);
        if (format.modulo < 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kHudModulo);
        }
    }
    if (tokenDoc.hasKey(kHudPad)) {
        format.pad = tokenDoc.getInt(kHudPad);
        if (format.pad < 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kHudPad);
        }
    }
    if (tokenDoc.hasKey(kHudNames)) {
        format.names = tokenDoc.getStringArray(kHudNames);
    }
    return format;
}

HudOverlay HudOverlayTomlReader::readOverlay(const tomlcfg::TomlDocument& overlayDoc) const {
    HudOverlay overlay;

    if (overlayDoc.hasKey(kHudColor)) {
        // Velo de color plano: no lleva hoja. Mezclar ambos es ambiguo.
        if (overlayDoc.hasKey(kHudSheetImage) || overlayDoc.hasKey(kHudFill)) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kHudColor);
        }
        overlay.color = readColor(overlayDoc);
        overlay.blend = readBlend(overlayDoc);
        readAlpha(overlayDoc, overlay);
        return overlay;
    }

    overlay.sheetImage = overlayDoc.getString(kHudSheetImage);
    if (overlay.sheetImage.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSheetImage);
    }

    const std::array<int, 2> cell = overlayDoc.getIntArray<2>(kHudCell);
    overlay.cellWidth = cell[0];
    overlay.cellHeight = cell[1];
    if (overlay.cellWidth <= 0 || overlay.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudCell);
    }

    overlay.region = readRegion(overlayDoc);
    overlay.anchor = readAnchor(overlayDoc);

    if (overlayDoc.hasKey(kHudMargin)) {
        const std::array<int, 2> margin = overlayDoc.getIntArray<2>(kHudMargin);
        overlay.marginX = margin[0];
        overlay.marginY = margin[1];
    }

    overlay.scale = overlayDoc.hasKey(kHudScale) ? overlayDoc.getInt(kHudScale) : kHudDefaultScale;
    if (overlay.scale <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudScale);
    }

    readAlpha(overlayDoc, overlay);

    if (overlayDoc.hasKey(kHudFill)) {
        overlay.fill = readFill(overlayDoc.getSubtable(kHudFill), overlay);
    }

    return overlay;
}

HudFill HudOverlayTomlReader::readFill(const tomlcfg::TomlDocument& fillDoc,
                                       const HudOverlay& overlay) const {
    HudFill fill;

    fill.value = fillDoc.getString(kHudValue);
    if (fill.value.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudValue);
    }

    fill.sheetImage = fillDoc.getString(kHudSheetImage);
    if (fill.sheetImage.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudSheetImage);
    }

    const std::array<int, 2> cell = fillDoc.getIntArray<2>(kHudCell);
    fill.cellWidth = cell[0];
    fill.cellHeight = cell[1];
    if (fill.cellWidth <= 0 || fill.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudCell);
    }

    fill.region = readRegion(fillDoc);
    if (fill.region.cols != 1 || fill.region.rows != 1) {
        // El relleno se estira desde UNA celda: el contenido opaco de
        // esa celda es el que llena la cavidad.
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudRegion);
    }

    const std::array<int, 4> cavity = fillDoc.getIntArray<4>(kHudCavity);
    fill.cavityX = cavity[0];
    fill.cavityY = cavity[1];
    fill.cavityWidth = cavity[2];
    fill.cavityHeight = cavity[3];
    if (fill.cavityX < 0 || fill.cavityY < 0 || fill.cavityWidth <= 0 || fill.cavityHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudCavity);
    }
    // La cavidad es relativa a la región del overlay (la cáscara).
    const int shellWidth = overlay.region.cols * overlay.cellWidth;
    const int shellHeight = overlay.region.rows * overlay.cellHeight;
    if (fill.cavityX + fill.cavityWidth > shellWidth ||
        fill.cavityY + fill.cavityHeight > shellHeight) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudCavity);
    }

    return fill;
}

void HudOverlayTomlReader::readAlpha(const tomlcfg::TomlDocument& overlayDoc,
                                     HudOverlay& overlay) const {
    if (overlayDoc.hasKey(kHudAlpha)) {
        overlay.alpha = overlayDoc.getInt(kHudAlpha);
        if (overlay.alpha < 0 || overlay.alpha > kHudMaxAlpha) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kHudAlpha);
        }
    }
}

Color HudOverlayTomlReader::readColor(const tomlcfg::TomlDocument& overlayDoc) const {
    // color = [r, g, b], cada canal 0..255. El alpha va en `alpha`.
    const std::array<int, 3> rgb = overlayDoc.getIntArray<3>(kHudColor);
    const bool invalid = std::any_of(rgb.begin(), rgb.end(), [](const int channel) {
        return channel < 0 || channel > kHudMaxAlpha;
    });
    if (invalid) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudColor);
    }
    return Color{rgb[0], rgb[1], rgb[2], kHudMaxAlpha};
}

SheetRegion HudOverlayTomlReader::readRegion(const tomlcfg::TomlDocument& overlayDoc) const {
    // region = [col, row, cols, rows]: celda de origen y cuántas celdas
    // abarca. Sin la clave, la región es una sola celda en (0, 0).
    if (!overlayDoc.hasKey(kHudRegion)) {
        return SheetRegion(SheetCell(0, 0), 1, 1);
    }
    const std::array<int, 4> region = overlayDoc.getIntArray<4>(kHudRegion);
    const int cols = region[2];
    const int rows = region[3];
    if (region[0] < 0 || region[1] < 0 || cols <= 0 || rows <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudRegion);
    }
    return SheetRegion(SheetCell(region[0], region[1]), cols, rows);
}

Anchor HudOverlayTomlReader::readAnchor(const tomlcfg::TomlDocument& overlayDoc) const {
    // Sin clave, el default es top_right (el caso del HUD de tiempo).
    if (!overlayDoc.hasKey(kHudAnchor)) {
        return Anchor::TopRight;
    }
    const std::optional<Anchor> anchor = AnchorLayout().fromName(overlayDoc.getString(kHudAnchor));
    if (!anchor.has_value()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudAnchor);
    }
    return *anchor;
}

std::map<std::string, BlendMode> HudOverlayTomlReader::blendNames() const {
    return {
            {kHudBlendAlpha, BlendMode::Alpha},
            {kHudBlendMultiply, BlendMode::Multiply},
    };
}

BlendMode HudOverlayTomlReader::readBlend(const tomlcfg::TomlDocument& overlayDoc) const {
    // Sin clave, el velo se mezcla con alpha (el caso por defecto).
    if (!overlayDoc.hasKey(kHudBlend)) {
        return BlendMode::Alpha;
    }
    const std::map<std::string, BlendMode> names = blendNames();
    const auto it = names.find(overlayDoc.getString(kHudBlend));
    if (it == names.end()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, kHudBlend);
    }
    return it->second;
}

}  // namespace world
