#pragma once

#include <vector>

#include "core/modal/ModalPopup.h"

namespace core {

// Los popups bloqueantes en orden de PRIORIDAD (el primero manda). Sabe
// qué hay abierto, los cierra, reparte ESC y clicks, y los dibuja; no
// conoce a ninguno en particular. Reemplaza las listas de "qué popup está
// abierto" que antes se repetían a mano en cada decisión de PlaySession.
class PopupStack {
public:
    // Registra un popup. El orden de registro es el orden de prioridad.
    void add(ModalPopup& popup);

    bool anyOpen() const;

    // El de mayor prioridad que está abierto (nullptr si ninguno).
    const ModalPopup* topOpen() const;

    void closeAll();

    // Cierra todos menos `keep` (el que acaba de abrirse y manda).
    void closeAllExcept(const ModalPopup& keep);

    void update(const ModalFrame& frame);

    // ESC: lo consume el primer popup abierto que lo acepte.
    bool dismiss(int iteration);

    // El click lo consume el popup abierto de mayor prioridad. Devuelve
    // true si alguno lo recibió (el mundo no debe verlo).
    bool routeClick(const game::PointerClick& click, const ModalFrame& frame);

    // Los abiertos se dibujan de menor a mayor prioridad: el que manda
    // queda arriba.
    void draw(const ModalFrame& frame);

private:
    std::vector<ModalPopup*> popups_;
};

}  // namespace core
