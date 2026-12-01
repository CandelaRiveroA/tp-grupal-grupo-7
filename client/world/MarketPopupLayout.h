#pragma once

#include <cstddef>
#include <vector>

#include "world/MarketPopupStyle.h"
#include "world/PagedModal.h"
#include "world/PixelBox.h"
#include "world/QualitySlotRow.h"

namespace world {

enum class MarketControl {
    None,
    PrevPage,
    NextPage,
};

class MarketPopupLayout {
public:
    MarketPopupLayout(int screenW, int screenH, const MarketPopupStyle& style);

    const PagedModalLayout& modal() const;
    const PixelBox& titleBox() const;
    const PixelBox& pageCounterBox() const;
    const PixelBox& headerBox() const;

    std::vector<PixelBox> cardBoxes(const std::vector<MarketItem>& items) const;

    PixelBox iconBox(const PixelBox& card) const;
    PixelBox labelBox(const PixelBox& card) const;
    PixelBox tieredLabelBox(const PixelBox& card) const;
    PixelBox coinBox(const PixelBox& card) const;
    PixelBox priceBox(const PixelBox& card) const;

    PixelBox qualitySlotBox(const PixelBox& card, std::size_t index) const;
    PixelBox qualitySpriteBox(const PixelBox& slot) const;
    PixelBox tierCoinBox(const PixelBox& slot) const;
    PixelBox tierPriceBox(const PixelBox& slot) const;

    MarketControl controlAt(int x, int y, std::size_t pageCount) const;

private:
    int cardHeightOf(const MarketItem& item) const;
    int contentLeft(const PixelBox& card) const;
    int innerTop(const PixelBox& card) const;
    PixelBox coinAt(int x, int centerY) const;

    MarketPopupStyle style_;
    PagedModalLayout modal_;
    QualitySlotRow qualitySlots_;
    PixelBox titleBox_{};
    PixelBox pageCounterBox_{};
    PixelBox headerBox_{};
};

}  // namespace world
