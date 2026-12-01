#include "furniture_catalog.h"

#include <algorithm>

bool FurnitureDefinition::supports(uint8_t facing) const {
    return facing < 4 && (facings & (1u << facing)) != 0;
}

std::pair<uint8_t, uint8_t> FurnitureDefinition::footprint(uint8_t facing) const {
    const bool lateral = facing == 1 || facing == 3;

    if (!lateral) {
        return {columns, rows};
    }

    if (side_columns > 0 && side_rows > 0) {
        return {side_columns, side_rows};
    }

    return {rows, columns};
}

const std::vector<FurnitureDefinition>& FurnitureCatalog::all() {
    // Precios de market.toml. Huella de piso, sin sumar la altura visual.
    static const std::vector<FurnitureDefinition> definitions = {
            {ItemID::DECORATION, 1, "mesa_1", 200, 2, 2, 1},
            {ItemID::DECORATION, 2, "mesa_2", 200, 2, 2, 1},
            {ItemID::DECORATION, 3, "mesa_3", 200, 2, 2, 1},
            {ItemID::DECORATION, 4, "mesa_4", 200, 2, 2, 1},
            {ItemID::DECORATION, 5, "mesa_5", 200, 2, 2, 1},
            {ItemID::DECORATION, 6, "mesa_6", 200, 2, 2, 1},
            {ItemID::DECORATION, 7, "mesa_7", 200, 2, 2, 1},
            {ItemID::DECORATION, 8, "mesa_8", 200, 2, 2, 1},
            {ItemID::DECORATION, 9, "silla_1", 90, 1, 1, 15},
            {ItemID::DECORATION, 10, "silla_2", 90, 1, 1, 15},
            {ItemID::DECORATION, 11, "silla_3", 90, 1, 1, 15},
            {ItemID::DECORATION, 12, "silla_4", 90, 1, 1, 15},
            {ItemID::CHEST, 1, "cofre", 300, 1, 1, 15},
            {ItemID::DECORATION, 13, "comoda_1", 250, 2, 1, 1},
            {ItemID::DECORATION, 14, "comoda_2", 250, 2, 1, 1},
            {ItemID::DECORATION, 15, "comoda_3", 250, 2, 1, 1},
            {ItemID::DECORATION, 16, "comoda_4", 250, 1, 1, 1},
            {ItemID::DECORATION, 17, "sillon_1", 400, 3, 1, 11, 2, 2},
            {ItemID::DECORATION, 18, "sillon_2", 400, 3, 1, 11, 2, 2},
            {ItemID::DECORATION, 19, "sillon_3", 400, 3, 1, 11, 2, 2},
            {ItemID::DECORATION, 20, "biblioteca_1", 350, 2, 1, 1},
            {ItemID::DECORATION, 21, "biblioteca_2", 350, 2, 1, 1},
            {ItemID::DECORATION, 22, "biblioteca_3", 350, 2, 1, 1},
            {ItemID::DECORATION, 23, "biblioteca_4", 350, 2, 1, 1},
            {ItemID::DECORATION, 24, "planta_1", 60, 1, 1, 1},
            {ItemID::DECORATION, 25, "planta_2", 60, 1, 1, 1},
            {ItemID::DECORATION, 26, "planta_3", 60, 1, 1, 1},
            {ItemID::DECORATION, 27, "planta_4", 60, 1, 1, 1},
            {ItemID::DECORATION, 28, "planta_5", 60, 1, 1, 1},
            {ItemID::DECORATION, 29, "planta_6", 60, 1, 1, 1},
    };
    return definitions;
}

const FurnitureDefinition* FurnitureCatalog::find(ItemID item, uint16_t model) {
    const auto& definitions = all();
    const auto found = std::find_if(
            definitions.begin(), definitions.end(),
            [=](const FurnitureDefinition& def) { return def.item == item && def.model == model; });
    return found == definitions.end() ? nullptr : &*found;
}
