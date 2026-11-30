#pragma once

#include <optional>
#include <string>
#include <vector>

#include "world/Color.h"
#include "world/CropQuality.h"
#include "world/PagedModal.h"
#include "world/QualitySlotRow.h"
#include "world/SpriteVisual.h"

namespace world {

struct MarketTier {
    CropQuality quality = CropQuality::Base;
    std::optional<int> price;
};

struct MarketItem {
    std::string contentId;
    std::string label;
    std::optional<int> price;
    std::vector<MarketTier> tiers;
};

struct MarketSection {
    std::string title;
    std::vector<MarketItem> items;
};

struct MarketTopBarStyle {
    int top = 0;
    int height = 0;
    int titleSize = 0;
    int counterWidth = 0;
    int counterSize = 0;
};

struct MarketHeaderStyle {
    int gap = 0;
    int height = 0;
    int titleSize = 0;
};

struct MarketCardStyle {
    int contentGap = 0;
    int perPage = 0;
    int height = 0;
    int tieredHeight = 0;
    int gap = 0;
    int padX = 0;
    int padY = 0;
    int border = 0;
    int iconColumnWidth = 0;
    int iconSize = 0;
    int iconGap = 0;
    int labelHeight = 0;
    int labelSize = 0;
    int priceWidth = 0;
    int priceSize = 0;
    int coinGap = 0;
};

struct MarketQualityRowStyle {
    QualitySlotStyle slot;
    int topGap = 0;
    int priceGap = 0;
    int priceSize = 0;
    int priceHeight = 0;
};

struct MarketPopupColors {
    Color inkMuted{};
    Color cardBg{};
    Color slotBg{};
    Color price{};
};

struct MarketPopupStyle {
    PagedModalSpec modal;
    MarketTopBarStyle topBar;
    MarketHeaderStyle header;
    MarketCardStyle card;
    MarketQualityRowStyle qualities;
    MarketPopupColors colors;
    SpriteVisual coin;
};

}  // namespace world
