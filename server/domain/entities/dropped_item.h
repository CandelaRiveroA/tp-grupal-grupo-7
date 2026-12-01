#ifndef DROPPED_ITEM_H
#define DROPPED_ITEM_H

#include <memory>

#include "../inventory/item.h"

#include "i_entity.h"

class DroppedItem: public IEntity {
private:
    std::unique_ptr<Item> payload;
    uint8_t amount;

public:
    DroppedItem(std::unique_ptr<Item> item, uint16_t x, uint16_t y, uint8_t amount = 1);
    ~DroppedItem() override = default;

    bool is_walkable() const override;
    void interact(Player& p, ToolType tool, World& w) override;
    void update(World& w) override;
    std::optional<CellSnapshot> snapshot() const override;
    bool pickup_on_take() const override;

    // Para persistencia
    const Item* get_item() const;
    uint8_t get_amount() const;
    uint16_t get_model_id() const override;
};

#endif  // DROPPED_ITEM_H
