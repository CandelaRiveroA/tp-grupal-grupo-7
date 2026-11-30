#pragma once

#include "game/LocalWorldView.h"
#include "game/PointerClick.h"
#include "world/PixelBox.h"
#include "world/ScenePixelMapper.h"

namespace core {

// Lo que cada popup necesita saber del tick: el estado que manda la fuente
// y el reloj del loop.
struct ModalFrame {
    const game::LocalWorldView& state;
    int iteration;
};

// Un popup que bloquea el mundo mientras está abierto (catálogo, metas,
// configuración, mapa, victoria, cofre, NPC). Cada uno es dueño de su estado
// y de su dibujo; PopupStack los trata a todos igual, así sumar un popup
// es sumar una clase y registrarla, sin tocar a los demás (convención §9).
class ModalPopup {
public:
    virtual ~ModalPopup() = default;

    virtual bool isOpen() const = 0;

    // Lo cierra sin ceremonia (cambio de escena, fin del día...). Cerrar uno
    // que no está abierto no hace nada.
    virtual void close() = 0;

    // ESC. Devuelve true si el popup consumió el ESC. Por defecto cierra.
    virtual bool dismiss(int iteration);

    // Se llama una vez por tick, abierto o no (observar el estado, el
    // arrastre de un deslizador, el hover...).
    virtual void update(const ModalFrame& frame);

    // Un click mientras está abierto. El popup lo consume entero: el mundo
    // no lo ve.
    virtual void onClick(const game::PointerClick& click, const ModalFrame& frame) = 0;

    // ¿El puntero está sobre algo apretable del popup? Decide el cursor.
    virtual bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const = 0;

    virtual void draw(const ModalFrame& frame) = 0;
};

}  // namespace core
