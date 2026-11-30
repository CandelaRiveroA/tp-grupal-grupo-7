#include "world/NpcCatalog.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/NpcKeys.h"
#include "world/TomlConfigReader.h"
#include "world/TomlKeys.h"
#include "world/TopmostHit.h"

namespace world {

bool NpcDef::hasPopup() const { return kind == NpcKind::Popup; }

bool NpcDef::isContainer() const { return kind == NpcKind::Container; }

GridCell NpcDef::cellIn(const NpcCells& placed) const {
    const auto found = placed.find(id);
    return found != placed.end() ? found->second : body.at;
}

NpcCatalog::NpcCatalog(const std::string& path):
        directions_{
                {"front", Direction::Front},
                {"back", Direction::Back},
                {"left", Direction::Left},
                {"right", Direction::Right},
        } {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        readStyles(doc);
        readCloseButton(doc);
        const std::size_t count = doc.arraySize("npcs");
        std::map<std::string, bool> ids;
        for (std::size_t i = 0; i < count; ++i) {
            NpcDef npc = readNpc(doc, i);
            if (!ids.emplace(npc.id, true).second) {
                throw ConfigError(ConfigErrorKind::InvalidValue,
                                  "npcs[" + std::to_string(i) + "].id");
            }
            npcs_.push_back(std::move(npc));
        }
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

void NpcCatalog::readStyles(const tomlcfg::TomlDocument& doc) {
    const std::vector<std::string> names = doc.subtableKeys(kNpcPopupStyles);
    if (names.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, kNpcPopupStyles);
    }
    for (const std::string& name: names) {
        styles_.emplace(name, readStyle(doc, name));
    }
    if (styles_.find(kNpcDefaultStyle) == styles_.end()) {
        throw ConfigError(ConfigErrorKind::MissingStructure,
                          std::string(kNpcPopupStyles) + kPathSeparator + kNpcDefaultStyle);
    }
}

void NpcCatalog::readCloseButton(const tomlcfg::TomlDocument& doc) {
    const std::string base = "container_close.";
    const std::array<int, 2> cell = doc.getIntArray<2>(base + "cell");
    const std::array<int, 2> at = doc.getIntArray<2>(base + "at");
    const std::array<int, 2> size = doc.getIntArray<2>(base + "size");
    const std::array<int, 2> inset = doc.getIntArray<2>(base + "inset");
    closeButton_.sheet = doc.getString(base + "sheet");
    closeButton_.cellWidth = cell[0];
    closeButton_.cellHeight = cell[1];
    closeButton_.cell = GridCell{at[0], at[1]};
    closeButton_.size = PixelSize{size[0], size[1]};
    closeButton_.inset = PixelPoint{inset[0], inset[1]};
    if (closeButton_.sheet.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "sheet");
    }
    if (closeButton_.cellWidth <= 0 || closeButton_.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "cell");
    }
    if (closeButton_.cell.column < 0 || closeButton_.cell.row < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "at");
    }
    if (closeButton_.size.width <= 0 || closeButton_.size.height <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "size");
    }
}

const CloseButton& NpcCatalog::closeButton() const { return closeButton_; }

NpcPopupStyle NpcCatalog::readStyle(const tomlcfg::TomlDocument& doc,
                                    const std::string& name) const {
    const TomlConfigReader reader = TomlConfigReader(doc).subtable(kNpcPopupStyles).subtable(name);
    NpcPopupStyle style;
    style.shell = ModalShellSpec(reader);
    style.portraitSize = reader.positiveSize(kNpcPortraitSize);
    style.padding = reader.nonNegativeInt(kNpcPadding);
    style.gap = reader.nonNegativeInt(kNpcGap);
    style.textWidth = reader.positiveInt(kNpcTextWidth);
    style.textSize = reader.positiveInt(kNpcTextSize);
    style.lineGap = reader.nonNegativeInt(kNpcLineGap);
    style.textColor = reader.color(kNpcTextColor);
    return style;
}

std::vector<GridCell> NpcCatalog::readCells(const tomlcfg::TomlDocument& doc,
                                            const std::string& path) const {
    std::vector<GridCell> result;
    const std::size_t count = doc.arraySize(path);
    for (std::size_t i = 0; i < count; ++i) {
        const std::string cellPath = path + "[" + std::to_string(i) + "]";
        const std::array<int, 2> cell = doc.getIntArray<2>(cellPath);
        if (cell[0] < 0 || cell[1] < 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, cellPath);
        }
        result.push_back(GridCell{cell[0], cell[1]});
    }
    return result;
}

std::vector<std::vector<GridCell>> NpcCatalog::readFrames(const tomlcfg::TomlDocument& doc,
                                                          const std::string& path) const {
    std::vector<std::vector<GridCell>> result;
    const std::size_t count = doc.arraySize(path);
    for (std::size_t i = 0; i < count; ++i) {
        result.push_back(readCells(doc, path + "[" + std::to_string(i) + "]"));
    }
    return result;
}

void NpcCatalog::readFurniture(const tomlcfg::TomlDocument& doc, const std::string& base,
                               NpcDef& npc) const {
    const std::string anchorPath = base + "furniture.anchor";
    if (doc.hasKey(anchorPath)) {
        const std::array<int, 2> anchor = doc.getIntArray<2>(anchorPath);
        if (anchor[0] < 0 || anchor[1] < 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, anchorPath);
        }
        npc.furnitureAnchor = GridCell{anchor[0], anchor[1]};
    }
    const std::string rowsPath = base + "furniture.enter.rows";
    if (!doc.hasKey(rowsPath)) {
        return;
    }
    const std::array<int, 2> rows = doc.getIntArray<2>(rowsPath);
    if (rows[0] < 0 || rows[1] < rows[0]) {
        throw ConfigError(ConfigErrorKind::InvalidValue, rowsPath);
    }
    const std::string facingPath = base + "furniture.enter.facing";
    const auto facing = directions_.find(doc.getString(facingPath));
    if (facing == directions_.end()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, facingPath);
    }
    npc.furnitureEnter = PropEnter{rows[0], rows[1], facing->second};
}

NpcDef NpcCatalog::readNpc(const tomlcfg::TomlDocument& doc, const std::size_t index) const {
    const std::string base = "npcs[" + std::to_string(index) + "].";
    NpcDef npc;
    npc.id = doc.getString(base + "id");
    npc.room = doc.getString(base + "room");
    if (doc.hasKey(base + "text")) {
        npc.text = doc.getString(base + "text");
    }
    if (!npc.text.empty()) {
        npc.kind = NpcKind::Popup;
    }
    if (npc.hasPopup()) {
        const std::string stylePath = base + "style";
        const std::string styleName =
                doc.hasKey(stylePath) ? doc.getString(stylePath) : kNpcDefaultStyle;
        const auto style = styles_.find(styleName);
        if (style == styles_.end()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, stylePath);
        }
        npc.popup = style->second;
    }

    const std::string containerPath = base + "container.grid";
    if (doc.hasKey(containerPath)) {
        const std::array<int, 2> grid = doc.getIntArray<2>(containerPath);
        if (grid[0] <= 0 || grid[1] <= 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, containerPath);
        }
        if (npc.hasPopup()) {
            // Un NPC es popup O contenedor, no las dos cosas.
            throw ConfigError(ConfigErrorKind::InvalidValue, containerPath);
        }
        npc.container = GridSpan{grid[0], grid[1]};
        npc.kind = NpcKind::Container;
    }

    readFurniture(doc, base, npc);

    const std::string bodyBase = base + "body.";
    npc.body.sheet = doc.getString(bodyBase + "sheet");
    const std::array<int, 2> bodyCell = doc.getIntArray<2>(bodyBase + "cell");
    const std::array<int, 2> bodyAt = doc.getIntArray<2>(bodyBase + "at");
    const std::array<int, 2> bodySpan = doc.getIntArray<2>(bodyBase + "span");
    npc.body.cellWidth = bodyCell[0];
    npc.body.cellHeight = bodyCell[1];
    npc.body.at = GridCell{bodyAt[0], bodyAt[1]};
    npc.body.span = GridSpan{bodySpan[0], bodySpan[1]};
    if (doc.hasKey(bodyBase + "drawn")) {
        const std::array<int, 2> drawn = doc.getIntArray<2>(bodyBase + "drawn");
        npc.body.drawn = PixelSize{drawn[0], drawn[1]};
    }
    if (doc.hasKey(bodyBase + "zoom")) {
        npc.body.zoom = doc.getBool(bodyBase + "zoom");
    }
    const std::string framesPath = bodyBase + "frames";
    if (doc.hasKey(framesPath)) {
        npc.body.frames = readFrames(doc, framesPath);
        npc.body.frameTicks = doc.getInt(bodyBase + "frame_ticks");
    }
    if (doc.hasKey(bodyBase + "cells")) {
        npc.body.cells = readCells(doc, bodyBase + "cells");
    } else if (!npc.body.frames.empty()) {
        npc.body.cells = npc.body.frames[0];
    } else {
        throw ConfigError(ConfigErrorKind::MissingStructure, bodyBase + "cells");
    }

    const std::string portraitBase = base + "portrait.";
    if (npc.hasPopup()) {
        npc.portrait.sheet = doc.getString(portraitBase + "sheet");
        const std::array<int, 2> portraitCell = doc.getIntArray<2>(portraitBase + "cell");
        const std::array<int, 4> region = doc.getIntArray<4>(portraitBase + "region");
        npc.portrait.cellWidth = portraitCell[0];
        npc.portrait.cellHeight = portraitCell[1];
        npc.portrait.at = GridCell{region[0], region[1]};
        npc.portrait.span = GridSpan{region[2], region[3]};
        npc.portrait.frame = readPortraitFrame(doc, portraitBase + kNpcFrame + kPathSeparator);
    }

    if (npc.id.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "id");
    }
    if (npc.room.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + "room");
    }
    if (npc.body.sheet.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "sheet");
    }
    if (npc.body.cellWidth <= 0 || npc.body.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "cell");
    }
    if (npc.body.at.column < 0 || npc.body.at.row < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "at");
    }
    if (npc.body.span.columns <= 0 || npc.body.span.rows <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "span");
    }
    if (npc.body.cells.size() !=
        static_cast<std::size_t>(npc.body.span.columns * npc.body.span.rows)) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "cells");
    }
    if ((npc.body.drawn.width > 0) != (npc.body.drawn.height > 0)) {
        throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "drawn");
    }
    if (!npc.body.frames.empty()) {
        const std::size_t cellCount =
                static_cast<std::size_t>(npc.body.span.columns * npc.body.span.rows);
        const bool wrongSize = std::any_of(npc.body.frames.begin(), npc.body.frames.end(),
                                           [cellCount](const std::vector<GridCell>& frame) {
                                               return frame.size() != cellCount;
                                           });
        if (wrongSize) {
            throw ConfigError(ConfigErrorKind::InvalidValue, framesPath);
        }
        if (npc.body.frames.size() < 2) {
            throw ConfigError(ConfigErrorKind::InvalidValue, framesPath);
        }
        if (npc.body.frameTicks <= 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, bodyBase + "frame_ticks");
        }
    }
    if (!npc.hasPopup()) {
        return npc;
    }
    if (npc.portrait.sheet.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, portraitBase + "sheet");
    }
    if (npc.portrait.cellWidth <= 0 || npc.portrait.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, portraitBase + "cell");
    }
    if (npc.portrait.at.column < 0 || npc.portrait.at.row < 0 || npc.portrait.span.columns <= 0 ||
        npc.portrait.span.rows <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, portraitBase + "region");
    }
    return npc;
}

std::vector<const NpcDef*> NpcCatalog::forRoom(const std::string& room) const {
    std::vector<const NpcDef*> result;
    for (const NpcDef& npc: npcs_) {
        if (npc.room == room) {
            result.push_back(&npc);
        }
    }
    return result;
}

const NpcDef* NpcCatalog::find(const std::string& id) const {
    const auto it = std::find_if(npcs_.begin(), npcs_.end(),
                                 [&id](const NpcDef& npc) { return npc.id == id; });
    return it == npcs_.end() ? nullptr : &*it;
}

const NpcDef* NpcCatalog::npcAt(const std::string& room, const PixelPoint& point,
                                const int cellPixelSize, const NpcCells& placed) const {
    const std::optional<std::size_t> index = TopmostHit().find(
            npcs_, point, [&](const NpcDef& npc, std::size_t) -> std::optional<PixelRect> {
                if (npc.room != room) {
                    return std::nullopt;
                }
                return npc.body.box(cellPixelSize, npc.cellIn(placed));
            });
    return index.has_value() ? &npcs_[*index] : nullptr;
}

std::optional<PortraitFrame> NpcCatalog::readPortraitFrame(const tomlcfg::TomlDocument& doc,
                                                           const std::string& base) const {
    if (!doc.hasKey(base + kNpcFrameSheet)) {
        return std::nullopt;
    }
    PortraitFrame frame;
    frame.sheet = doc.getString(base + kNpcFrameSheet);
    if (frame.sheet.empty()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + kNpcFrameSheet);
    }
    const std::array<int, 2> cell = doc.getIntArray<2>(base + kNpcFrameCell);
    frame.cellWidth = cell[0];
    frame.cellHeight = cell[1];
    if (frame.cellWidth <= 0 || frame.cellHeight <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + kNpcFrameCell);
    }
    frame.inset = doc.getInt(base + kNpcFrameInset);
    if (frame.inset < 0 || 2 * frame.inset >= frame.cellWidth ||
        2 * frame.inset >= frame.cellHeight) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + kNpcFrameInset);
    }
    if (doc.hasKey(base + kNpcFrameOffset)) {
        const std::array<int, 2> offset = doc.getIntArray<2>(base + kNpcFrameOffset);
        frame.offsetX = offset[0];
        frame.offsetY = offset[1];
    }
    return frame;
}

}  // namespace world
