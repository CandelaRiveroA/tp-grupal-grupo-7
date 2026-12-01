#ifndef FURNITURE_H
#define FURNITURE_H

#include <cstdint>

#include "../entities/i_entity.h"
#include "../inventory/item_types.h"

// Mueble (decoración) del mundo: se coloca en una celda, se destruye de un
// solo golpe de pico y deja un DecorationItem en el piso. La subclase
// decide qué pasa al usarlo con la mano (la cama pide dormir).
class Furniture: public IEntity {
protected:
    ItemID drop_id;
    uint16_t model_id;
    uint8_t facing;

    // Base: sin efecto. Solo se llama con la mano y parado en la celda.
    virtual void on_use(Player& p, World& w);

public:
    Furniture(uint16_t x, uint16_t y, ItemID drop_id, uint16_t model_id, uint8_t facing = 0);
    ~Furniture() override = default;
    Furniture(const Furniture&) = delete;
    Furniture& operator=(const Furniture&) = delete;
    Furniture(Furniture&&) = default;
    Furniture& operator=(Furniture&&) = default;

    bool is_walkable() const override;
    uint16_t get_model_id() const override;
    uint8_t furniture_facing() const override;
    bool occupies(uint16_t x, uint16_t y) const override;
    void interact(Player& p, ToolType tool, World& w) override;
    std::optional<CellSnapshot> snapshot() const override;

    // Para persistencia se reutiliza get_model_id(), declarado arriba.
    ItemID get_drop_id() const;
};

#endif  // FURNITURE_H
