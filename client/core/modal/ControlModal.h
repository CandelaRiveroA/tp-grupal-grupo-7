#pragma once

#include <functional>
#include <map>

#include "core/modal/ModalPopup.h"

namespace core {

// Los controles que tienen los popups de páginas con botones (catálogo y
// metas): flechas de página, ayuda y donar.
enum class ModalControl { None, Help, PrevPage, NextPage, Donate };

// Un popup cuyo click cae sobre uno de sus controles. La subclase dice qué
// control hay bajo un punto (con SU geometría) y qué hace cada uno; el
// despacho del click y el cursor son los mismos para todos.
class ControlModal: public ModalPopup {
public:
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;

protected:
    // El control bajo el punto (None si no hay ninguno).
    virtual ModalControl controlAt(const world::PixelPoint& point,
                                   const ModalFrame& frame) const = 0;

    // Qué hace el control al apretarlo.
    void bind(ModalControl control, std::function<void()> action);

private:
    std::map<ModalControl, std::function<void()>> actions_;
};

}  // namespace core
