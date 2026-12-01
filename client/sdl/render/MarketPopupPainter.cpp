#include "sdl/render/MarketPopupPainter.h"

#include "sdl/render/TextRenderer.h"
#include "world/ContentCatalog.h"
#include "world/CropCatalog.h"
#include "world/MarketKeys.h"

namespace sdl {

MarketPopupPainter::MarketPopupPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                                       SheetCache& sheets, const world::ContentCatalog& content,
                                       const world::CropCatalog& crops,
                                       const world::MarketPopupStyle& style):
        text_(text),
        content_(content),
        crops_(crops),
        style_(style),
        modalPainter_(context, panel, text, style.modal),
        sprites_(sheets),
        qualitySlots_(modalPainter_, sprites_) {}

void MarketPopupPainter::draw(const std::vector<world::MarketPage>& pages,
                              const std::size_t pageIndex, const std::string& title,
                              const int screenW, const int screenH) {
    if (pages.empty()) {
        return;
    }
    const std::size_t active = pageIndex % pages.size();
    const world::MarketPage& page = pages[active];
    const world::MarketPopupLayout layout(screenW, screenH, style_);
    modalPainter_.drawShell(layout.modal(), screenW, screenH);
    drawTopBar(layout, title, active, pages.size());
    text_.drawLeft(page.title, layout.headerBox(), style_.modal.shell.inkColor,
                   style_.header.titleSize, true);
    const std::vector<world::PixelBox> cards = layout.cardBoxes(page.items);
    for (std::size_t i = 0; i < page.items.size(); ++i) {
        drawCard(layout, page.items[i], cards[i]);
    }
    if (pages.size() > 1) {
        modalPainter_.drawArrows(layout.modal());
    }
}

void MarketPopupPainter::drawTopBar(const world::MarketPopupLayout& layout,
                                    const std::string& title, const std::size_t pageIndex,
                                    const std::size_t pageCount) {
    text_.drawLeft(title, layout.titleBox(), style_.colors.inkMuted, style_.topBar.titleSize);
    const std::string counter =
            std::to_string(pageIndex + 1) + world::kMarketPageSeparator + std::to_string(pageCount);
    text_.draw(counter, layout.pageCounterBox(), style_.colors.inkMuted, style_.topBar.counterSize,
               true);
}

void MarketPopupPainter::drawCard(const world::MarketPopupLayout& layout,
                                  const world::MarketItem& item, const world::PixelBox& card) {
    modalPainter_.drawBorderedBox(card, style_.colors.cardBg, style_.modal.shell.woodBorderColor,
                                  style_.card.border);
    drawIcon(item.contentId, layout.iconBox(card));
    if (item.tiers.empty()) {
        drawSimple(layout, item, card);
    } else {
        drawTiered(layout, item, card);
    }
}

void MarketPopupPainter::drawSimple(const world::MarketPopupLayout& layout,
                                    const world::MarketItem& item, const world::PixelBox& card) {
    text_.drawLeft(item.label, layout.labelBox(card), style_.modal.shell.inkColor,
                   style_.card.labelSize);
    if (item.price.has_value()) {
        drawPrice(layout.coinBox(card), layout.priceBox(card), *item.price, style_.card.priceSize);
    }
}

void MarketPopupPainter::drawTiered(const world::MarketPopupLayout& layout,
                                    const world::MarketItem& item, const world::PixelBox& card) {
    text_.drawLeft(item.label, layout.tieredLabelBox(card), style_.modal.shell.inkColor,
                   style_.card.labelSize);
    for (std::size_t i = 0; i < item.tiers.size(); ++i) {
        const world::PixelBox slot = layout.qualitySlotBox(card, i);
        drawTierSlot(item, item.tiers[i], slot, layout.qualitySpriteBox(slot));
        if (item.tiers[i].price.has_value()) {
            drawPrice(layout.tierCoinBox(slot), layout.tierPriceBox(slot), *item.tiers[i].price,
                      style_.qualities.priceSize);
        }
    }
}

void MarketPopupPainter::drawTierSlot(const world::MarketItem& item, const world::MarketTier& tier,
                                      const world::PixelBox& slot, const world::PixelBox& sprite) {
    const QualitySlotLook look{style_.colors.slotBg, style_.modal.shell.woodBorderColor,
                               style_.qualities.slot.border};
    if (const world::CropDefinition* crop = crops_.find(item.contentId)) {
        qualitySlots_.drawSlot(*crop, tier.quality, slot, sprite, look);
        return;
    }
    modalPainter_.drawBorderedBox(slot, look.fill, look.border, look.borderPx);
    drawIcon(item.contentId, sprite);
}

void MarketPopupPainter::drawIcon(const std::string& contentId, const world::PixelBox& box) {
    if (const world::SpriteVisual* visual = content_.find(contentId)) {
        sprites_.drawFitted(*visual, box);
    }
}

void MarketPopupPainter::drawPrice(const world::PixelBox& coin, const world::PixelBox& price,
                                   const int amount, const int size) {
    sprites_.draw(style_.coin, coin);
    text_.drawLeft(std::to_string(amount), price, style_.colors.price, size);
}

}  // namespace sdl
