#pragma once

#include <vector>

#include "world/ChatLayout.h"
#include "world/PixelBox.h"

namespace world {

// Geometría del chatbox: historial arriba y tipeo abajo, pegados; los
// altos son px de superficies ya renderizadas.
struct ChatPanel {
    // Sin historial (o sin tipeo) la caja llega con height 0.
    PixelBox history;
    PixelBox input;
};

// Calcula las cajas del chatbox a partir de sus datos (ChatLayout).
// Geometría pura, sin SDL (convención §9).
class ChatPanelLayout {
public:
    explicit ChatPanelLayout(const ChatLayout& layout);

    // Ancho de las cajas, topeado para no comerse los márgenes laterales.
    int boxWidth(int windowWidth) const;

    // El input arranca en input_fraction y el historial se apila arriba suyo
    ChatPanel panels(int windowWidth, int windowHeight, int inputSurfaceHeight,
                     const std::vector<int>& historySurfaceHeights) const;

private:
    // Fila (px) donde arranca la caja de tipeo.
    int inputTop(int windowHeight) const;

    ChatLayout layout_;
};

}  // namespace world
