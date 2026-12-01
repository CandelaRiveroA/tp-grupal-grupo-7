#include "sdl/render/PanelPainter.h"

#include "core/Constants.h"
#include "sdl/context/SdlContext.h"

namespace sdl {

PanelPainter::PanelPainter(SdlContext& context, const world::InventoryLayout& layout):
        layout_(layout),
        sheet_(context, core::assetPath(layout.sheetImage), layout.cellWidth, layout.cellHeight) {}

void PanelPainter::drawFrame(const world::FrameLayout& frame, const bool drawEdges) {
    const auto drawPiece = [&](const world::FrameLayout::Piece& piece) {
        sheet_.drawBlock(
                piece.cell.col, piece.cell.row, piece.srcCols, piece.srcRows,
                SDL2pp::Rect(piece.dest.x, piece.dest.y, piece.dest.width, piece.dest.height));
    };
    for (const world::FrameLayout::Piece& corner: frame.corners) {
        drawPiece(corner);
    }
    if (drawEdges) {
        for (const world::FrameLayout::Piece& edge: frame.edges) {
            drawPiece(edge);
        }
    }
}

void PanelPainter::drawSlotBackground(const world::PixelBox& box) {
    sheet_.draw(layout_.slotCol, layout_.slotRow,
                SDL2pp::Rect(box.x, box.y, box.width, box.height));
}

void PanelPainter::drawPanel(const world::PixelBox& box, const int columns, const int rows) {
    // Sin el borde interior de cada slot (la profundidad) y sin ítems.
    for (const world::PixelBox& slot: layout_.slotBoxes(box, columns, rows)) {
        drawSlotBackground(slot);
    }
    if (layout_.frame.enabled) {
        drawFrame(layout_.frameLayout(box));
    }
}

}  // namespace sdl
