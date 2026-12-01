#pragma once

#include <vector>

#include "game/LocalWorldView.h"
#include "sdl/render/DigitPainter.h"
#include "sdl/render/PanelPainter.h"
#include "sdl/render/SheetCache.h"
#include "sdl/render/SpriteSheet.h"
#include "world/InventoryLayout.h"

namespace sdl {
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace sdl {

class InventoryHud {
public:
    InventoryHud(SdlContext& context, const world::InventoryLayout& layout, PanelPainter& panel,
                 DigitPainter& digits, TextRenderer& text);

    void draw(const std::vector<game::ViewInventorySlot>& inventory, int activeSlot,
              bool trashHovered);

    // La figura completa del inventario en la caja pedida: el panel
    // (PanelPainter::drawPanel) y, encima, los slots con lo mismo que la barra (marco
    // de cada slot, íconos y cantidades). `activeSlot` < 0 = sin marcar.
    void drawGrid(const world::PixelBox& box, int columns, int rows,
                  const std::vector<game::ViewInventorySlot>& inventorySlots, int activeSlot);

private:
    void drawTrash(bool hovered);

    // Marco de cada slot, marco del activo, íconos y cantidades sobre las
    // cajas dadas (compartido por la barra y por cualquier grilla).
    void drawSlotContents(const std::vector<world::PixelBox>& boxes,
                          const std::vector<game::ViewInventorySlot>& inventory, int activeSlot);

    // Dibuja el número 'count' arriba-derecha del slot (solo si count>1).
    void drawCount(const world::PixelBox& slot, int count);

    // Dibuja el número de atajo ("1".."9", "0" para la 10) arriba-izquierda en la barra.
    void drawSlotLabels(const std::vector<world::PixelBox>& boxes);

    SdlContext& context_;
    world::InventoryLayout layout_;
    DigitPainter& digits_;
    TextRenderer& text_;
    PanelPainter& panel_;
    SheetCache itemSheets_;
};

}  // namespace sdl
