#include "world/MarketPopupLayout.h"

#include <algorithm>

namespace world {

MarketPopupLayout::MarketPopupLayout(const int screenW, const int screenH,
                                     const MarketPopupStyle& style):
        style_(style),
        modal_(screenW, screenH, style_.modal,
               style_.topBar.top + style_.topBar.height + style_.header.gap + style_.header.height +
                       style_.card.contentGap,
               style_.modal.shell.framePad),
        qualitySlots_(style_.qualities.slot) {
    const PixelBox& panel = modal_.panel();
    const int framePad = style_.modal.shell.framePad;
    const int left = panel.x + framePad;
    const int counterX = panel.x + panel.width - framePad - style_.topBar.counterWidth;
    const int top = panel.y + style_.topBar.top;
    titleBox_ = PixelBox{left, top, std::max(1, counterX - left), style_.topBar.height};
    pageCounterBox_ = PixelBox{counterX, top, style_.topBar.counterWidth, style_.topBar.height};
    headerBox_ = PixelBox{left, top + style_.topBar.height + style_.header.gap,
                          std::max(1, panel.width - 2 * framePad), style_.header.height};
}

const PagedModalLayout& MarketPopupLayout::modal() const { return modal_; }

const PixelBox& MarketPopupLayout::titleBox() const { return titleBox_; }

const PixelBox& MarketPopupLayout::pageCounterBox() const { return pageCounterBox_; }

const PixelBox& MarketPopupLayout::headerBox() const { return headerBox_; }

std::vector<PixelBox> MarketPopupLayout::cardBoxes(const std::vector<MarketItem>& items) const {
    const PixelBox& area = modal_.innerContentRect();
    int total = 0;
    for (const MarketItem& item: items) {
        total += cardHeightOf(item);
    }
    if (!items.empty()) {
        total += static_cast<int>(items.size() - 1) * style_.card.gap;
    }
    int top = area.y + std::max(0, area.height - total) / 2;
    std::vector<PixelBox> boxes;
    for (const MarketItem& item: items) {
        const int height = cardHeightOf(item);
        boxes.push_back(PixelBox{area.x, top, area.width, height});
        top += height + style_.card.gap;
    }
    return boxes;
}

PixelBox MarketPopupLayout::iconBox(const PixelBox& card) const {
    const int size = style_.card.iconSize;
    const int centerX = card.x + style_.card.padX + style_.card.iconColumnWidth / 2;
    return PixelBox{centerX - size / 2, card.y + (card.height - size) / 2, size, size};
}

PixelBox MarketPopupLayout::labelBox(const PixelBox& card) const {
    const int left = contentLeft(card);
    const int right = card.x + card.width - style_.card.padX - style_.card.priceWidth;
    return PixelBox{left, card.y, std::max(1, right - left), card.height};
}

PixelBox MarketPopupLayout::tieredLabelBox(const PixelBox& card) const {
    const int left = contentLeft(card);
    const int right = card.x + card.width - style_.card.padX;
    return PixelBox{left, innerTop(card), std::max(1, right - left), style_.card.labelHeight};
}

PixelBox MarketPopupLayout::coinBox(const PixelBox& card) const {
    return coinAt(card.x + card.width - style_.card.padX - style_.card.priceWidth,
                  card.y + card.height / 2);
}

PixelBox MarketPopupLayout::priceBox(const PixelBox& card) const {
    const int offset = style_.coin.displayWidth() + style_.card.coinGap;
    const int left = card.x + card.width - style_.card.padX - style_.card.priceWidth + offset;
    return PixelBox{left, card.y, std::max(1, style_.card.priceWidth - offset), card.height};
}

PixelBox MarketPopupLayout::qualitySlotBox(const PixelBox& card, const std::size_t index) const {
    return qualitySlots_.slotBox(contentLeft(card),
                                 innerTop(card) + style_.card.labelHeight + style_.qualities.topGap,
                                 index);
}

PixelBox MarketPopupLayout::qualitySpriteBox(const PixelBox& slot) const {
    return qualitySlots_.spriteBox(slot);
}

PixelBox MarketPopupLayout::tierCoinBox(const PixelBox& slot) const {
    const int rowTop = slot.y + slot.height + style_.qualities.priceGap;
    return coinAt(slot.x, rowTop + style_.qualities.priceHeight / 2);
}

PixelBox MarketPopupLayout::tierPriceBox(const PixelBox& slot) const {
    const int offset = style_.coin.displayWidth() + style_.card.coinGap;
    const int width = slot.width + style_.qualities.slot.gap - offset;
    return PixelBox{slot.x + offset, slot.y + slot.height + style_.qualities.priceGap,
                    std::max(1, width), style_.qualities.priceHeight};
}

MarketControl MarketPopupLayout::controlAt(const int x, const int y,
                                           const std::size_t pageCount) const {
    if (pageCount <= 1) {
        return MarketControl::None;
    }
    if (modal_.hitsLeftArrow(x, y)) {
        return MarketControl::PrevPage;
    }
    if (modal_.hitsRightArrow(x, y)) {
        return MarketControl::NextPage;
    }
    return MarketControl::None;
}

int MarketPopupLayout::cardHeightOf(const MarketItem& item) const {
    return item.tiers.empty() ? style_.card.height : style_.card.tieredHeight;
}

int MarketPopupLayout::contentLeft(const PixelBox& card) const {
    return card.x + style_.card.padX + style_.card.iconColumnWidth + style_.card.iconGap;
}

int MarketPopupLayout::innerTop(const PixelBox& card) const {
    return card.y + style_.card.border + style_.card.padY;
}

PixelBox MarketPopupLayout::coinAt(const int x, const int centerY) const {
    const int width = style_.coin.displayWidth();
    const int height = style_.coin.displayHeight();
    return PixelBox{x, centerY - height / 2, width, height};
}

}  // namespace world
