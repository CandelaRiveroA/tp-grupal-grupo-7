#pragma once

namespace world {

// Ítem del juego (vocabulario del juego: herramientas y productos).
// Agregar uno = un valor acá + sus datos visuales en inventory.toml.
enum class ItemKind {
    Shovel,
    Pickaxe,
    WateringCan,
    Sword,
    Egg,
    Milk,
};

}  // namespace world
