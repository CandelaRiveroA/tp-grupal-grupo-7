#include "world/InventoryTomlReader.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "world/ConfigError.h"
#include "world/InventoryKeys.h"
#include "world/WorldConstants.h"

namespace world {

using Kind = ConfigErrorKind;

InventoryTomlReader::InventoryTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

InventoryLayout InventoryTomlReader::read() const {
    InventoryLayout layout;

    layout.sheetImage = doc_.getString(kInventorySheetImage);
    const std::array<int, 2> cell = doc_.getIntArray<2>(kInventorySheetCell);
    layout.cellWidth = cell[0];
    layout.cellHeight = cell[1];
    if (layout.cellWidth <= 0 || layout.cellHeight <= 0) {
        throw ConfigError(Kind::InvalidValue, kInventorySheetCell);
    }

    const std::array<int, 2> slot = doc_.getIntArray<2>(kInventorySlotCell);
    layout.slotCol = slot[0];
    layout.slotRow = slot[1];
    if (layout.slotCol < 0 || layout.slotRow < 0) {
        throw ConfigError(Kind::InvalidValue, kInventorySlotCell);
    }

    layout.count = doc_.getInt(kInventoryBarCount);
    if (layout.count <= 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarCount);
    }

    layout.scale = doc_.getInt(kInventoryBarScale);
    if (layout.scale <= 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarScale);
    }

    layout.gap = doc_.getInt(kInventoryBarGap);
    if (layout.gap < 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarGap);
    }

    layout.margin = doc_.getInt(kInventoryBarMargin);
    if (layout.margin < 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarMargin);
    }

    requireBottomCenterAnchor(doc_.getString(kInventoryBarAnchor));

    layout.uiScale = doc_.hasKey(kInventoryBarUiScale) ? doc_.getDouble(kInventoryBarUiScale) : 1.0;
    if (layout.uiScale <= 0.0) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarUiScale);
    }

    layout.itemPad = doc_.hasKey(kInventoryBarItemPad) ? doc_.getInt(kInventoryBarItemPad) : -1;

    if (doc_.hasKey(kInventoryBarDigitScale)) {
        layout.digitScale = doc_.getDouble(kInventoryBarDigitScale);
        if (layout.digitScale <= 0.0) {
            throw ConfigError(Kind::InvalidValue, kInventoryBarDigitScale);
        }
    }

    if (doc_.hasKey(kInventoryBarDigitMargin)) {
        layout.digitMargin = doc_.getInt(kInventoryBarDigitMargin);
    }

    // digit_margin_x: margen solo para el eje X, admite negativos para
    // empujar el número hacia afuera del borde derecho del slot.
    // Si no se declara, countBoxes usa digitMargin como fallback.
    if (doc_.hasKey(kInventoryBarDigitMarginX)) {
        layout.digitMarginX = doc_.getInt(kInventoryBarDigitMarginX);
    }

    // digit_gap: separación extra entre dígitos (admite negativos para
    // solapar y compensar el padding interno del sprite).
    if (doc_.hasKey(kInventoryBarDigitGap)) {
        layout.digitGap = doc_.getInt(kInventoryBarDigitGap);
    }

    if (doc_.hasKey(kInventoryFrame)) {
        readFrame(kInventoryFrame, layout.frame);
    }

    if (doc_.hasKey(kInventorySlotFrame)) {
        readFrame(kInventorySlotFrame, layout.slotFrame);
    }

    if (doc_.hasKey(kInventoryActiveSlotFrame)) {
        readFrame(kInventoryActiveSlotFrame, layout.activeSlotFrame);
    }

    if (doc_.hasKey(kInventoryItems)) {
        readItems(layout);
    }

    if (doc_.hasKey(kInventoryTrash)) {
        readTrash(layout);
    }

    if (doc_.hasKey(kInventorySlotLabel)) {
        readSlotLabel(layout);
    }

    return layout;
}

void InventoryTomlReader::readItems(world::InventoryLayout& layout) const {
    const std::vector<std::string> names = doc_.subtableKeys(kInventoryItems);
    for (const std::string& name: names) {
        const std::string base = path_.join(kInventoryItems, name);
        // contentId = nombre de la subtabla. No se traduce a ningún
        // enum: el inventario es genérico. El sprite se lee completo
        // con el lector compartido (sheet/cell/at/drawn).
        layout.content.visuals.emplace(name, world::SpriteVisual(doc_, base, kInventoryItemAt));
        // Vistas opcionales (costado, atrás): contenido propio
        // `<id>_<vista>`, sin rasgos.
        for (const char* view: kInventoryItemViews) {
            const std::string viewBase = path_.join(base, view);
            if (doc_.hasKey(viewBase)) {
                layout.content.visuals.emplace(
                        name + "_" + view, world::SpriteVisual(doc_, viewBase, kInventoryItemAt));
            }
        }
        // droppable (opcional, default false): rasgo del contenido
        // (¿se puede soltar del inventario?). Vive en la tabla de
        // rasgos, no en la apariencia.
        const std::string droppablePath = path_.join(base, kInventoryDroppable);
        layout.traits.set(name, world::ContentTrait{doc_.hasKey(droppablePath) &&
                                                    doc_.getBool(droppablePath)});
        // slot_drawn (opcional): el tamaño en la celda del
        // inventario, que puede diferir del `drawn` del mapa.
        const std::string slotPath = path_.join(base, kInventorySlotDrawn);
        if (doc_.hasKey(slotPath)) {
            const std::array<int, 2> size = doc_.getIntArray<2>(slotPath);
            if (size[0] <= 0 || size[1] <= 0) {
                throw ConfigError(Kind::InvalidValue, slotPath);
            }
            layout.slotDrawn.emplace(name, PixelSize{size[0], size[1]});
        }
    }
}

void InventoryTomlReader::readTrash(world::InventoryLayout& layout) const {
    TrashButton& trash = layout.trash;
    trash.enabled = true;
    trash.sheetImage = doc_.getString(kInventoryTrashImage);
    if (trash.sheetImage.empty()) {
        throw ConfigError(Kind::InvalidValue, kInventoryTrashImage);
    }
    const std::array<int, 2> cell = doc_.getIntArray<2>(kInventoryTrashCell);
    trash.cellWidth = cell[0];
    trash.cellHeight = cell[1];
    if (trash.cellWidth <= 0 || trash.cellHeight <= 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryTrashCell);
    }
    trash.size = doc_.getDouble(kInventoryTrashSize);
    if (trash.size <= 0.0) {
        throw ConfigError(Kind::InvalidValue, kInventoryTrashSize);
    }
    trash.gap = doc_.getInt(kInventoryTrashGap);
    if (trash.gap < 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryTrashGap);
    }
    trash.iconPad = doc_.hasKey(kInventoryTrashIconPad) ? doc_.getInt(kInventoryTrashIconPad) : 0;
    if (trash.iconPad < 0) {
        throw ConfigError(Kind::InvalidValue, kInventoryTrashIconPad);
    }
    if (doc_.hasKey(kInventoryTrashHoverTint)) {
        const std::array<int, 3> tint = doc_.getIntArray<3>(kInventoryTrashHoverTint);
        const bool invalid = std::any_of(tint.begin(), tint.end(), [](const int channel) {
            return channel < 0 || channel > 255;
        });
        if (invalid) {
            throw ConfigError(Kind::InvalidValue, kInventoryTrashHoverTint);
        }
        trash.hoverTint = Color{tint[0], tint[1], tint[2], 255};
    }
}

void InventoryTomlReader::readSlotLabel(world::InventoryLayout& layout) const {
    SlotLabelStyle& label = layout.slotLabel;
    label.enabled = true;
    label.font = doc_.hasKey(kInventorySlotLabelFont) ? doc_.getString(kInventorySlotLabelFont) :
                                                        world::kDefaultFontFace;
    if (label.font.empty()) {
        throw ConfigError(Kind::InvalidValue, kInventorySlotLabelFont);
    }
    label.fontSize = doc_.getInt(kInventorySlotLabelSize);
    if (label.fontSize <= 0) {
        throw ConfigError(Kind::InvalidValue, kInventorySlotLabelSize);
    }
    label.bold = doc_.hasKey(kInventorySlotLabelBold) && doc_.getBool(kInventorySlotLabelBold);
    const std::array<int, 4> rgba = doc_.getIntArray<4>(kInventorySlotLabelColor);
    const bool invalid = std::any_of(rgba.begin(), rgba.end(), [](const int channel) {
        return channel < 0 || channel > 255;
    });
    if (invalid) {
        throw ConfigError(Kind::InvalidValue, kInventorySlotLabelColor);
    }
    label.color = Color{rgba[0], rgba[1], rgba[2], rgba[3]};
    if (doc_.hasKey(kInventorySlotLabelOffset)) {
        const std::array<int, 2> offset = doc_.getIntArray<2>(kInventorySlotLabelOffset);
        label.offset = PixelPoint{offset[0], offset[1]};
    }
}

void InventoryTomlReader::readFrame(const std::string& section, world::FrameCells& frame) const {
    frame.enabled = true;

    frame.borderCells = doc_.getInt(path_.join(section, kInventoryBorderCells));
    if (frame.borderCells <= 0) {
        throw ConfigError(Kind::InvalidValue, path_.join(section, kInventoryBorderCells));
    }

    frame.thickness = doc_.getInt(path_.join(section, kInventoryThickness));
    if (frame.thickness <= 0) {
        throw ConfigError(Kind::InvalidValue, path_.join(section, kInventoryThickness));
    }

    const std::string insetKey = path_.join(section, kInventoryInset);
    frame.inset = doc_.hasKey(insetKey) ? doc_.getInt(insetKey) : 0;
    if (frame.inset < 0) {
        throw ConfigError(Kind::InvalidValue, insetKey);
    }

    const std::string cornersKey = path_.join(section, kInventoryCornersOnly);
    frame.cornersOnly = doc_.hasKey(cornersKey) ? doc_.getBool(cornersKey) : false;

    frame.topLeft = readCell(path_.join(section, kInventoryTopLeft));
    frame.topRight = readCell(path_.join(section, kInventoryTopRight));
    frame.bottomLeft = readCell(path_.join(section, kInventoryBottomLeft));
    frame.bottomRight = readCell(path_.join(section, kInventoryBottomRight));

    if (!frame.cornersOnly) {
        frame.top = readCell(path_.join(section, kInventoryTop));
        frame.bottom = readCell(path_.join(section, kInventoryBottom));
        frame.left = readCell(path_.join(section, kInventoryLeft));
        frame.right = readCell(path_.join(section, kInventoryRight));
    }
}

SheetCell InventoryTomlReader::readCell(const std::string& key) const {
    return SheetCell(doc_, key);
}

void InventoryTomlReader::requireBottomCenterAnchor(const std::string& anchor) const {
    if (anchor != kInventoryAnchorBottomCenter) {
        throw ConfigError(Kind::InvalidValue, kInventoryBarAnchor);
    }
}

}  // namespace world
