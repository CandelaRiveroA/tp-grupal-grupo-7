#pragma once

#include <array>

#include "world/PixelBox.h"

namespace world {

// Las nueve cajas de un marco 9-slice dentro de una caja: cuatro
// esquinas, cuatro bordes y el centro. Orden fijo: esquinas arriba-izq,
// arriba-der, abajo-izq, abajo-der; bordes arriba, abajo, izquierda,
// derecha.
struct NineSliceBoxes {
    std::array<PixelBox, 4> corners;
    std::array<PixelBox, 4> edges;
    PixelBox center;
};

// Geometría pura del 9-slice (sin SDL): UNA sola cuenta compartida por
// el marco del inventario, el de los slots y el cartel de obtenidos
// (convención §9: no duplicar aritmética).
class NineSliceLayout {
public:
    // `thickness` es el lado de las esquinas y el grosor de los bordes.
    NineSliceBoxes boxes(const PixelBox& box, int thickness) const;
};

}  // namespace world
