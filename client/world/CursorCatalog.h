#pragma once

#include <map>

#include "world/PixelBox.h"
#include "world/ScenePixelMapper.h"
#include "world/SpriteVisual.h"

namespace world {

// Estado visual del puntero. Agregar una variante = un valor acá + su
// entrada en cursors.toml; el dibujo no cambia.
enum class CursorKind {
    Normal,
    Interactive,
    Gift,
    Grab,
};

struct CursorCatalog {
    std::map<CursorKind, SpriteVisual> visuals;

    // Punto del sprite que se alinea con la posición del puntero.
    PixelPoint hotspot;

    // Una sola búsqueda: nullptr si la variante no está en el TOML.
    const SpriteVisual* find(CursorKind kind) const;

    // Dónde se dibuja el sprite para que su hotspot quede sobre el
    // puntero. Tamaño: el `drawn` si lo declara, si no el de la celda; el
    // hotspot escala con ese tamaño para que la punta no se corra.
    PixelBox drawBoxAt(const SpriteVisual& visual, const PixelPoint& pointer) const;
};

}  // namespace world
