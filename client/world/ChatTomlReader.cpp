#include "world/ChatTomlReader.h"

#include <array>

#include "world/ChatKeys.h"
#include "world/ConfigError.h"

namespace world {

using Kind = ConfigErrorKind;

ChatTomlReader::ChatTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

ChatLayout ChatTomlReader::read() const {
    if (!doc_.hasKey(kChat)) {
        throw ConfigError(Kind::MissingStructure, kChat);
    }

    const tomlcfg::TomlDocument chat = doc_.getSubtable(kChat);

    ChatLayout layout;
    layout.sheetImage = chat.getString(kChatSheet);
    if (layout.sheetImage.empty()) {
        throw ConfigError(Kind::InvalidValue, kChatSheet);
    }

    const std::array<int, 2> cell = chat.getIntArray<2>(kChatCell);
    layout.sheetCellWidth = cell[0];
    layout.sheetCellHeight = cell[1];
    if (layout.sheetCellWidth <= 0 || layout.sheetCellHeight <= 0) {
        throw ConfigError(Kind::InvalidValue, kChatCell);
    }

    // El grosor del marco puede ser 0 (sin 9-slice), pero no negativo.
    layout.sheetBorder = chat.getInt(kChatBorder);
    if (layout.sheetBorder < 0) {
        throw ConfigError(Kind::InvalidValue, kChatBorder);
    }

    layout.widthFraction = chat.getDouble(kChatWidthFraction);
    if (layout.widthFraction <= 0.0 || layout.widthFraction > 1.0) {
        throw ConfigError(Kind::InvalidValue, kChatWidthFraction);
    }

    layout.marginX = chat.getInt(kChatMarginX);
    layout.marginBottom = chat.getInt(kChatMarginBottom);

    layout.inputFraction = chat.getDouble(kChatInputFraction);
    if (layout.inputFraction <= 0.0 || layout.inputFraction > 1.0) {
        throw ConfigError(Kind::InvalidValue, kChatInputFraction);
    }

    layout.textPad = chat.getInt(kChatTextPad);
    layout.fontSize = chat.getInt(kChatFontSize);
    // Cara de fuente opcional (ui/text.toml [[font.face]]).
    if (chat.hasKey(kChatFont)) {
        layout.fontFace = chat.getString(kChatFont);
    }
    if (layout.textPad < 0) {
        throw ConfigError(Kind::InvalidValue, kChatTextPad);
    }
    if (layout.fontSize <= 0) {
        throw ConfigError(Kind::InvalidValue, kChatFontSize);
    }

    const std::array<int, 4> color = chat.getIntArray<4>(kChatColor);
    layout.textColor = Color{color[0], color[1], color[2], color[3]};

    layout.previewAlpha = chat.getInt(kChatPreviewAlpha);
    if (layout.previewAlpha < 0 || layout.previewAlpha > 255) {
        throw ConfigError(Kind::InvalidValue, kChatPreviewAlpha);
    }

    layout.previewRows = chat.getInt(kChatPreviewRows);
    if (layout.previewRows <= 0) {
        throw ConfigError(Kind::InvalidValue, kChatPreviewRows);
    }

    layout.systemName = chat.getString(kChatSystemName);
    if (layout.systemName.empty()) {
        throw ConfigError(Kind::InvalidValue, kChatSystemName);
    }

    return layout;
}

}  // namespace world
