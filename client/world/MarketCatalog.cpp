#include "world/MarketCatalog.h"

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <utility>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"
#include "world/MarketKeys.h"
#include "world/TomlConfigReader.h"

namespace world {

MarketCatalog::MarketCatalog(const std::string& path) {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        readStyle(doc);
        readSides(doc);
        readQualities(doc);
        readProducts(doc);
        readMerchants(doc);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

const MarketPopupStyle& MarketCatalog::style() const { return style_; }

const std::map<MarketSide, std::string>& MarketCatalog::sideTitles() const { return sideTitles_; }

const std::string* MarketCatalog::labelOf(const std::string& contentId) const {
    const auto found = labels_.find(contentId);
    return found != labels_.end() ? &found->second : nullptr;
}

const std::string& MarketCatalog::titleOf(const std::string& npcId) const {
    const auto found = titles_.find(npcId);
    return found != titles_.end() ? found->second : emptyTitle_;
}

bool MarketCatalog::hasMerchant(const std::string& npcId) const {
    return defaults_.find(npcId) != defaults_.end();
}

const MarketQualityStyle* MarketCatalog::qualityOf(const CropQuality quality) const {
    const auto found = qualities_.find(quality);
    return found != qualities_.end() ? &found->second : nullptr;
}

std::vector<MarketEntry> MarketCatalog::defaultEntries(const std::string& npcId, int set) const {
    std::vector<MarketEntry> entries;
    const auto found = defaults_.find(npcId);
    if (found == defaults_.end()) {
        return entries;
    }
    for (const DefaultEntry& candidate: found->second) {
        if (candidate.sets.empty() ||
            std::find(candidate.sets.begin(), candidate.sets.end(), set) != candidate.sets.end()) {
            entries.push_back(candidate.entry);
        }
    }
    return entries;
}

void MarketCatalog::readStyle(const tomlcfg::TomlDocument& doc) {
    style_.modal = PagedModalSpec(doc);
    const TomlConfigReader popup = TomlConfigReader(doc).subtable(kMarketPopup);
    style_.topBar = MarketTopBarStyle{
            popup.nonNegativeInt(kMarketTitleTop), popup.positiveInt(kMarketTitleHeight),
            popup.positiveInt(kMarketTitleSize), popup.positiveInt(kMarketCounterWidth),
            popup.positiveInt(kMarketCounterSize)};
    style_.header = MarketHeaderStyle{popup.nonNegativeInt(kMarketHeaderGap),
                                      popup.positiveInt(kMarketHeaderHeight),
                                      popup.positiveInt(kMarketHeaderSize)};
    MarketCardStyle& card = style_.card;
    card.contentGap = popup.nonNegativeInt(kMarketContentGap);
    card.perPage = popup.positiveInt(kMarketCardsPerPage);
    card.height = popup.positiveInt(kMarketCardHeight);
    card.tieredHeight = popup.positiveInt(kMarketTieredCardHeight);
    card.gap = popup.nonNegativeInt(kMarketCardGap);
    card.padX = popup.nonNegativeInt(kMarketCardPadX);
    card.padY = popup.nonNegativeInt(kMarketCardPadY);
    card.border = popup.nonNegativeInt(kMarketCardBorder);
    card.iconColumnWidth = popup.positiveInt(kMarketIconColumnWidth);
    card.iconSize = popup.positiveInt(kMarketIconSize);
    card.iconGap = popup.nonNegativeInt(kMarketIconGap);
    card.labelHeight = popup.positiveInt(kMarketLabelHeight);
    card.labelSize = popup.positiveInt(kMarketLabelSize);
    card.priceWidth = popup.positiveInt(kMarketPriceWidth);
    card.priceSize = popup.positiveInt(kMarketPriceSize);
    card.coinGap = popup.nonNegativeInt(kMarketCoinGap);
    MarketQualityRowStyle& qualities = style_.qualities;
    qualities.slot = QualitySlotStyle{popup.positiveInt(kMarketQualitySlotSize),
                                      popup.nonNegativeInt(kMarketQualitySlotGap),
                                      popup.nonNegativeInt(kMarketQualitySlotPad),
                                      popup.nonNegativeInt(kMarketQualitySlotBorder)};
    qualities.topGap = popup.nonNegativeInt(kMarketQualityTopGap);
    qualities.priceGap = popup.nonNegativeInt(kMarketQualityPriceGap);
    qualities.priceSize = popup.positiveInt(kMarketQualityPriceSize);
    qualities.priceHeight = popup.positiveInt(kMarketQualityPriceHeight);
    style_.colors = MarketPopupColors{popup.color(kMarketInkMuted), popup.color(kMarketCardBg),
                                      popup.color(kMarketSlotBg), popup.color(kMarketPriceColor)};
    style_.coin = SpriteVisual(doc, popup.pathFor(kMarketCoin), kMarketCoinAt);
    requireCardsFit(popup);
}

void MarketCatalog::requireCardsFit(const TomlConfigReader& popup) const {
    const MarketCardStyle& card = style_.card;
    const MarketQualityRowStyle& qualities = style_.qualities;
    const int tieredContent = 2 * (card.border + card.padY) + card.labelHeight + qualities.topGap +
                              qualities.slot.size + qualities.priceGap + qualities.priceHeight;
    if (tieredContent > card.tieredHeight) {
        throw ConfigError(ConfigErrorKind::InvalidValue, popup.pathFor(kMarketTieredCardHeight));
    }
    const int contentTop = style_.topBar.top + style_.topBar.height + style_.header.gap +
                           style_.header.height + card.contentGap;
    const int available = style_.modal.shell.minHeight - contentTop - style_.modal.shell.framePad;
    const int tallest = std::max(card.height, card.tieredHeight);
    const int needed = card.perPage * tallest + (card.perPage - 1) * card.gap;
    if (needed > available) {
        throw ConfigError(ConfigErrorKind::InvalidValue, popup.pathFor(kMarketCardsPerPage));
    }
}

void MarketCatalog::readSides(const tomlcfg::TomlDocument& doc) {
    for (const auto& [name, side]: sideNames_.entries()) {
        const std::string path = "sides." + name;
        const std::string title = doc.getString(path);
        if (title.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, path);
        }
        sideTitles_.emplace(side, title);
    }
}

void MarketCatalog::readQualities(const tomlcfg::TomlDocument& doc) {
    for (const auto& [name, quality]: qualityNames_.entries()) {
        const std::string base = "qualities." + name;
        MarketQualityStyle style;
        style.multiplier = doc.getDouble(base + ".multiplier");
        if (style.multiplier <= 0.0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + ".multiplier");
        }
        qualities_.emplace(quality, std::move(style));
    }
}

void MarketCatalog::readProducts(const tomlcfg::TomlDocument& doc) {
    const std::vector<tomlcfg::TomlDocument> products = doc.getTableArray("products");
    if (products.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, "products");
    }
    for (std::size_t i = 0; i < products.size(); ++i) {
        const std::string base = "products[" + std::to_string(i) + "]";
        const std::string contentId = products[i].getString("content_id");
        const std::string label = products[i].getString("label");
        if (contentId.empty() || labels_.count(contentId) > 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + ".content_id");
        }
        if (label.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + ".label");
        }
        labels_.emplace(contentId, label);
    }
}

void MarketCatalog::readMerchants(const tomlcfg::TomlDocument& doc) {
    const std::vector<tomlcfg::TomlDocument> merchants = doc.getTableArray("merchants");
    if (merchants.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, "merchants");
    }
    for (std::size_t m = 0; m < merchants.size(); ++m) {
        const std::string base = "merchants[" + std::to_string(m) + "]";
        const std::string npc = merchants[m].getString("npc");
        if (npc.empty() || defaults_.count(npc) > 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + ".npc");
        }
        const std::string title = merchants[m].getString(kMarketMerchantTitle);
        if (title.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + "." + kMarketMerchantTitle);
        }
        titles_.emplace(npc, title);
        const std::vector<tomlcfg::TomlDocument> offer = merchants[m].getTableArray("offer");
        if (offer.empty()) {
            throw ConfigError(ConfigErrorKind::MissingStructure, base + ".offer");
        }
        std::vector<DefaultEntry>& target = defaults_[npc];
        for (std::size_t i = 0; i < offer.size(); ++i) {
            for (DefaultEntry& entry:
                 readEntries(offer[i], base + ".offer[" + std::to_string(i) + "]")) {
                target.push_back(std::move(entry));
            }
        }
    }
}

std::vector<MarketCatalog::DefaultEntry> MarketCatalog::readEntries(
        const tomlcfg::TomlDocument& doc, const std::string& base) const {
    DefaultEntry plain = readEntry(doc, base);
    if (!doc.hasKey("qualities") || !doc.getBool("qualities")) {
        return {plain};
    }
    // Una entrada por calidad declarada, con el monto base escalado por
    // su multiplicador (truncado, como el servidor).
    std::vector<DefaultEntry> expanded;
    for (const auto& [quality, style]: qualities_) {
        DefaultEntry variant = plain;
        variant.entry.quality = quality;
        if (plain.entry.price.has_value()) {
            variant.entry.price = static_cast<int>(*plain.entry.price * style.multiplier);
        }
        expanded.push_back(std::move(variant));
    }
    return expanded;
}

MarketCatalog::DefaultEntry MarketCatalog::readEntry(const tomlcfg::TomlDocument& doc,
                                                     const std::string& base) const {
    DefaultEntry result;
    MarketEntry& entry = result.entry;
    entry.contentId = doc.getString("content_id");
    const std::optional<MarketSide> side = sideNames_.find(doc.getString("side"));
    if (!side.has_value()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + ".side");
    }
    entry.side = *side;
    if (labels_.count(entry.contentId) == 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, base + ".content_id");
    }
    if (doc.hasKey("price")) {
        entry.price = doc.getInt("price");
        if (*entry.price < 0) {
            throw ConfigError(ConfigErrorKind::InvalidValue, base + ".price");
        }
    }
    // Estilos rotativos en que aparece (opcional; sin `sets` = todos).
    if (doc.hasKey("sets")) {
        const std::size_t count = doc.arraySize("sets");
        for (std::size_t i = 0; i < count; ++i) {
            const int set = doc.getInt("sets[" + std::to_string(i) + "]");
            if (set < 0) {
                throw ConfigError(ConfigErrorKind::InvalidValue, base + ".sets");
            }
            result.sets.push_back(set);
        }
    }
    return result;
}

}  // namespace world
