#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "world/ScenePixelMapper.h"

namespace world {

// "El último dibujado gana": entre los elementos de una lista dibujada en
// orden, el que queda más arriba bajo un punto es el último cuya caja lo
// contiene. UNA sola regla para todo lo que se toca (entidades, ítems,
// muebles, NPCs, edificios, entrables). `boxOf` da la caja de cada
// elemento (nullopt = no se puede tocar). Es plantilla por necesidad: cada
// lista es de su propio tipo.
class TopmostHit {
public:
    template <typename Item, typename BoxOf>
    std::optional<std::size_t> find(const std::vector<Item>& items, const PixelPoint& point,
                                    BoxOf boxOf) const {
        for (std::size_t i = items.size(); i > 0; --i) {
            const std::optional<PixelRect> box = boxOf(items[i - 1], i - 1);
            if (box.has_value() && box->contains(point.x, point.y)) {
                return i - 1;
            }
        }
        return std::nullopt;
    }
};

}  // namespace world
