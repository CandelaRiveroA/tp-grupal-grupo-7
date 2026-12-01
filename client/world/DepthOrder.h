#pragma once

#include <cstdint>
#include <vector>

namespace world {

// El orden del enum es el desempate a igual fila: lo fijo (elementos,
// muebles) va antes que las entidades, y los NPCs encima de ellas.
enum class DepthKind {
    Element,
    Furniture,
    Entity,
    Npc,
};

// Qué dibujar y en qué posición del orden: el índice es el del
// elemento de la escena o el de la entidad de la vista, según `kind`.
struct DepthItem {
    int row;
    DepthKind kind;
    std::uint32_t index;
};

class DepthOrder {
public:
    void clear();

    void addElement(int baseRow, std::uint32_t index);

    // Un mueble colocado, por la fila de su base.
    void addFurniture(int baseRow, std::uint32_t index);

    void addEntity(int row, std::uint32_t index);

    // Un NPC estático (comerciante), por la fila de sus pies.
    void addNpc(int baseRow, std::uint32_t index);

    // Ordenado por fila (estable: a igual fila y tipo, el orden en que
    // se agregaron).
    const std::vector<DepthItem>& sorted();

private:
    std::vector<DepthItem> items_;
    bool sortedNow_ = false;
};

}  // namespace world
