#pragma once

#include <array>

namespace world {

// Claves de inventory.toml (InventoryTomlReader).
constexpr const char* kInventorySheet = "sheet";
constexpr const char* kInventorySheetImage = "sheet.image";
constexpr const char* kInventorySheetCell = "sheet.cell";
constexpr const char* kInventorySlotCell = "slot.cell";
constexpr const char* kInventoryBarCount = "bar.count";
constexpr const char* kInventoryBarScale = "bar.scale";
constexpr const char* kInventoryBarGap = "bar.gap";
constexpr const char* kInventoryBarAnchor = "bar.anchor";
constexpr const char* kInventoryBarMargin = "bar.margin";
constexpr const char* kInventoryBarUiScale = "bar.ui_scale";
constexpr const char* kInventoryBarItemPad = "bar.item_pad";
constexpr const char* kInventoryFrame = "frame";
constexpr const char* kInventorySlotFrame = "slot_frame";
constexpr const char* kInventoryActiveSlotFrame = "active_slot_frame";
constexpr const char* kInventoryTrash = "trash";
constexpr const char* kInventoryTrashImage = "trash.image";
constexpr const char* kInventoryTrashCell = "trash.cell";
constexpr const char* kInventoryTrashSize = "trash.size";
constexpr const char* kInventoryTrashGap = "trash.gap";
constexpr const char* kInventoryTrashIconPad = "trash.icon_pad";
constexpr const char* kInventoryTrashHoverTint = "trash.hover_tint";
constexpr const char* kInventoryBorderCells = "border_cells";
constexpr const char* kInventoryThickness = "thickness";
constexpr const char* kInventoryInset = "inset";
constexpr const char* kInventoryCornersOnly = "corners_only";
constexpr const char* kInventoryTopLeft = "top_left";
constexpr const char* kInventoryTopRight = "top_right";
constexpr const char* kInventoryBottomLeft = "bottom_left";
constexpr const char* kInventoryBottomRight = "bottom_right";
constexpr const char* kInventoryTop = "top";
constexpr const char* kInventoryBottom = "bottom";
constexpr const char* kInventoryLeft = "left";
constexpr const char* kInventoryRight = "right";
constexpr const char* kInventoryAnchorBottomCenter = "bottom_center";
constexpr const char* kInventoryItems = "items";
constexpr const char* kInventoryItemAt = "at";
constexpr const char* kInventoryItemViewSide = "side";
constexpr const char* kInventoryItemViewBack = "back";
constexpr std::array<const char*, 2> kInventoryItemViews = {kInventoryItemViewSide,
                                                            kInventoryItemViewBack};
constexpr const char* kInventorySlotDrawn = "slot_drawn";
constexpr const char* kInventoryDroppable = "droppable";
constexpr const char* kInventoryBarDigitScale = "bar.digit_scale";
constexpr const char* kInventoryBarDigitMargin = "bar.digit_margin";
constexpr const char* kInventoryBarDigitMarginX = "bar.digit_margin_x";
constexpr const char* kInventoryBarDigitGap = "bar.digit_gap";
constexpr const char* kInventorySlotLabel = "slot_label";
constexpr const char* kInventorySlotLabelFont = "slot_label.font";
constexpr const char* kInventorySlotLabelSize = "slot_label.size";
constexpr const char* kInventorySlotLabelBold = "slot_label.bold";
constexpr const char* kInventorySlotLabelColor = "slot_label.color";
constexpr const char* kInventorySlotLabelOffset = "slot_label.offset";

}  // namespace world
