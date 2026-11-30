#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "sdl/render/PagedModalPainter.h"
#include "sdl/render/QualitySlotsPainter.h"
#include "sdl/render/SpriteDrawer.h"
#include "world/MarketPaging.h"
#include "world/MarketPopupLayout.h"
#include "world/MarketPopupStyle.h"

namespace world {
class ContentCatalog;
class CropCatalog;
}  // namespace world

namespace sdl {

class PanelPainter;
class SdlContext;
class SheetCache;
class TextRenderer;

class MarketPopupPainter {
public:
    MarketPopupPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                       SheetCache& sheets, const world::ContentCatalog& content,
                       const world::CropCatalog& crops, const world::MarketPopupStyle& style);

    void draw(const std::vector<world::MarketPage>& pages, std::size_t pageIndex,
              const std::string& title, int screenW, int screenH);

private:
    void drawTopBar(const world::MarketPopupLayout& layout, const std::string& title,
                    std::size_t pageIndex, std::size_t pageCount);
    void drawCard(const world::MarketPopupLayout& layout, const world::MarketItem& item,
                  const world::PixelBox& card);
    void drawSimple(const world::MarketPopupLayout& layout, const world::MarketItem& item,
                    const world::PixelBox& card);
    void drawTiered(const world::MarketPopupLayout& layout, const world::MarketItem& item,
                    const world::PixelBox& card);
    void drawTierSlot(const world::MarketItem& item, const world::MarketTier& tier,
                      const world::PixelBox& slot, const world::PixelBox& sprite);
    void drawIcon(const std::string& contentId, const world::PixelBox& box);
    void drawPrice(const world::PixelBox& coin, const world::PixelBox& price, int amount, int size);

    TextRenderer& text_;
    const world::ContentCatalog& content_;
    const world::CropCatalog& crops_;
    const world::MarketPopupStyle& style_;
    PagedModalPainter modalPainter_;
    SpriteDrawer sprites_;
    QualitySlotsPainter qualitySlots_;
};

}  // namespace sdl
