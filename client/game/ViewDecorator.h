#pragma once

#include "game/LocalWorldView.h"

namespace game {

// Un retoque de PRESENTACIÓN sobre la vista del servidor (la pose de
// "meterse" en la cama, el agradecimiento de un regalo...). Cada
// decorador pisa solo lo que le toca de una copia de la vista; el estado
// de juego queda intacto. PlaySession los aplica en orden, una vez por
// tick (convención §6: presentación separada del estado).
class ViewDecorator {
public:
    virtual ~ViewDecorator() = default;

    virtual void decorate(LocalWorldView& view) const = 0;
};

}  // namespace game
