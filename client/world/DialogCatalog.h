#pragma once

#include <map>
#include <optional>
#include <vector>

#include "world/Indication.h"
#include "world/ScenePixelMapper.h"
#include "world/SpriteVisual.h"

namespace world {

// Animación de aparición de un diálogo: secuencia de celdas sobre una
// hoja común (sheet/cell/drawn en `sprite`) + su ritmo. One-shot por
// defecto: avanza hasta el último frame y se queda ahí ("informa").
struct DialogAnimation {
    SpriteVisual sprite;
    std::vector<SheetCell> frames;
    int frameTicks = 1;
    bool loops = false;

    // Si la animación debe DESAPARECER al terminar (en vez de quedarse
    // en el último frame). Default false: los avisos que informan
    // siguen visibles mientras la fuente mantenga la indicación.
    bool hideAtEnd = false;

    int frameIndexAt(int animationTick) const;

    bool finishedAt(int animationTick) const;

    int durationTicks() const;
};

struct DialogData {
    DialogAnimation animation;

    std::optional<SpriteVisual> content;

    PixelPoint contentOffset;

    PixelPoint anchorOffset;
};

struct DialogCatalog {
    std::map<Indication, DialogData> dialogs;

    // Una sola búsqueda: nullptr si la indicación no tiene diálogo.
    const DialogData* find(Indication indication) const;
};

}  // namespace world
