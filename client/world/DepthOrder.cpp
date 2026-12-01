#include "world/DepthOrder.h"

#include <algorithm>

namespace world {

void DepthOrder::clear() {
    items_.clear();
    sortedNow_ = false;
}

void DepthOrder::addElement(int baseRow, std::uint32_t index) {
    items_.push_back(DepthItem{baseRow, DepthKind::Element, index});
    sortedNow_ = false;
}

void DepthOrder::addFurniture(int baseRow, std::uint32_t index) {
    items_.push_back(DepthItem{baseRow, DepthKind::Furniture, index});
    sortedNow_ = false;
}

void DepthOrder::addEntity(int row, std::uint32_t index) {
    items_.push_back(DepthItem{row, DepthKind::Entity, index});
    sortedNow_ = false;
}

void DepthOrder::addNpc(int baseRow, std::uint32_t index) {
    items_.push_back(DepthItem{baseRow, DepthKind::Npc, index});
    sortedNow_ = false;
}

const std::vector<DepthItem>& DepthOrder::sorted() {
    // Siempre se ordena: las entidades también se tapan entre sí (el
    // jugador y un animal en la misma escena), no solo contra lo fijo.
    if (!sortedNow_) {
        // Orden del enum: a igual fila lo fijo va antes que la entidad.
        std::stable_sort(items_.begin(), items_.end(),
                         [](const DepthItem& left, const DepthItem& right) {
                             if (left.row != right.row) {
                                 return left.row < right.row;
                             }
                             return left.kind < right.kind;
                         });
        sortedNow_ = true;
    }
    return items_;
}

}  // namespace world
