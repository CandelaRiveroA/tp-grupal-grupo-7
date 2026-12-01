#pragma once

#include "sdl/render/SpriteSheet.h"
#include "world/InventoryLayout.h"

namespace sdl {

class SdlContext;

// La figura del panel del juego (la del inventario): los cuadros de fondo
// en grilla y el marco de madera 9-slice, desde la hoja de inventory.toml.
// La comparten la barra del inventario y todos los popups; ninguno de
// ellos depende del HUD del inventario para tener su marco.
class PanelPainter {
public:
    PanelPainter(SdlContext& context, const world::InventoryLayout& layout);

    // La figura "vacía" en la caja pedida: los cuadros (grilla
    // columns×rows; 0×0 = solo el marco) y, encima, el marco.
    void drawPanel(const world::PixelBox& box, int columns, int rows);

    // Un cuadro de fondo (el de un slot).
    void drawSlotBackground(const world::PixelBox& box);

    // Las piezas de un marco: esquinas y, si `drawEdges`, los bordes.
    void drawFrame(const world::FrameLayout& frame, bool drawEdges = true);

private:
    const world::InventoryLayout& layout_;
    SpriteSheet sheet_;
};

}  // namespace sdl
