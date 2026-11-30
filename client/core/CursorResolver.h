#pragma once

#include "core/SleepFlow.h"
#include "core/WorldTargeting.h"
#include "core/modal/PopupStack.h"
#include "world/CursorCatalog.h"
#include "world/InventoryLayout.h"

namespace sdl {
class SdlContext;
}

namespace core {

// Lo que hace falta saber del frame para elegir el cursor.
struct CursorProbe {
    world::PixelPoint screen;
    world::PixelPoint world;
    const game::PickTarget& target;
    const ModalFrame& frame;
    const world::NpcCells& npcCells;
};

// Qué cursor se dibuja: con un popup abierto solo cuenta lo apretable del
// popup; con el mundo libre, lo que haya bajo el puntero.
class CursorResolver {
public:
    CursorResolver(const sdl::SdlContext& context, const world::InventoryLayout& inventory,
                   const PopupStack& popups, const SleepFlow& sleep,
                   const WorldTargeting& targeting);

    world::CursorKind resolve(const CursorProbe& probe) const;

private:
    const sdl::SdlContext& context_;
    const world::InventoryLayout& inventory_;
    const PopupStack& popups_;
    const SleepFlow& sleep_;
    const WorldTargeting& targeting_;
};

}  // namespace core
