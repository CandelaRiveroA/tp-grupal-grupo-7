#ifndef FURNITURE_CATALOG_H
#define FURNITURE_CATALOG_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../inventory/item_types.h"

struct FurnitureDefinition {
    ItemID item;
    uint16_t model;
    std::string content_id;
    uint16_t price;
    uint8_t columns;
    uint8_t rows;
    uint8_t facings;
    // Opcionales: si son cero, el giro intercambia filas y columnas.
    uint8_t side_columns = 0;
    uint8_t side_rows = 0;

    bool supports(uint8_t facing) const;
    std::pair<uint8_t, uint8_t> footprint(uint8_t facing) const;
};

class FurnitureCatalog {
public:
    static const std::vector<FurnitureDefinition>& all();
    static const FurnitureDefinition* find(ItemID item, uint16_t model);
};

#endif
