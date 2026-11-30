#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include "../server/domain/map/world.h"
#include "../server/domain/entities/player.h"
#include "../server/domain/inventory/item_types.h"

bool has_item(const Player& player, ItemID id);
bool cell_has_item(World& world, uint16_t x, uint16_t y, ItemID id);
bool cell_has_furniture(const World& world, uint16_t x, uint16_t y);

// El jugador empieza solo con herramientas (slots 0..3). Los tests que
// necesitan semillas las reciben con esto: una tanda de 20 de cada cultivo
// en los slots 4..7, en el orden frutilla, verdeo, papa, calabaza.
void give_starter_seeds(Player& player);

#endif // TEST_HELPERS_H