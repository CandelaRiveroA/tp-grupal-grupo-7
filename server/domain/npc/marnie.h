#ifndef MARNIE_H
#define MARNIE_H

#include <cstdint>
#include <map>
#include <string>

#include "../../game_config.h"
#include "../animals/animal_catalog.h"
#include "../animals/animal_purchase.h"

#include "merchant.h"

class Marnie: public Merchant {
private:
    std::map<AnimalPurchaseResult, std::string> purchase_errors;
    AnimalCatalog animal_catalog;

protected:
    std::string handle_buy(Player& p, const std::string& item_name, uint16_t qty,
                           World& w) override;
    std::string handle_sell(Player& p, const std::string& item_name, uint16_t qty,
                            World& w) override;

public:
    explicit Marnie(uint16_t x, uint16_t y, const GameConfig& config = GameConfig::defaults());
    ~Marnie() override = default;
    std::optional<uint16_t> buy_price(ItemID item, uint8_t quality = 1) const override;
};

#endif  // MARNIE_H
