#include "core/CursorResolver.h"

#include "sdl/context/SdlContext.h"

namespace core {

CursorResolver::CursorResolver(const sdl::SdlContext& context,
                               const world::InventoryLayout& inventory, const PopupStack& popups,
                               const SleepFlow& sleep, const WorldTargeting& targeting):
        context_(context),
        inventory_(inventory),
        popups_(popups),
        sleep_(sleep),
        targeting_(targeting) {}

world::CursorKind CursorResolver::resolve(const CursorProbe& probe) const {
    const game::LocalWorldView& state = probe.frame.state;
    if (const ModalPopup* top = popups_.topOpen()) {
        return top->overControl(probe.screen, probe.frame) ? world::CursorKind::Interactive :
                                                             world::CursorKind::Normal;
    }
    if (sleep_.modal()) {
        return sleep_.overControl(probe.screen) ? world::CursorKind::Interactive :
                                                  world::CursorKind::Normal;
    }
    if (inventory_.isOverTrash(context_.width(), context_.height(), probe.screen)) {
        return targeting_.activeSlotOccupied(state) ? world::CursorKind::Interactive :
                                                      world::CursorKind::Normal;
    }
    if (targeting_.isGiftTarget(probe.target, state)) {
        return world::CursorKind::Gift;
    }
    if (targeting_.isGrabbable(probe.target, state)) {
        return world::CursorKind::Grab;
    }
    if (targeting_.overInteractive(probe.world, probe.target, state, probe.npcCells)) {
        return world::CursorKind::Interactive;
    }
    return world::CursorKind::Normal;
}

}  // namespace core
