#include "core/modal/ContainerModal.h"

#include <optional>

#include "common/common_command.h"
#include "core/SessionAudio.h"
#include "game/FurnitureKey.h"
#include "game/GameClient.h"
#include "game/PropAnimator.h"
#include "sdl/context/SdlContext.h"
#include "sdl/input/InputManager.h"
#include "sdl/render/InventoryHud.h"
#include "world/NpcCatalog.h"
#include "world/WorldConstants.h"

namespace core {

ContainerModal::ContainerModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
                               const world::InventoryLayout& inventory,
                               const world::NpcCatalog& npcs, game::PropAnimator& props,
                               game::GameClient& client, const sdl::InputManager& input,
                               SessionAudio& audio):
        context_(context),
        inventoryHud_(inventoryHud),
        inventory_(inventory),
        npcs_(npcs),
        props_(props),
        client_(client),
        input_(input),
        audio_(audio),
        session_(inventory),
        closeButton_(context) {}

void ContainerModal::sync(const game::LocalWorldView& view, const std::string& sceneId) {
    if (!view.openContainer || (!view.mapId.empty() && view.mapId != sceneId)) {
        open_ = nullptr;
        session_.close();
        return;
    }
    const auto cell = *view.openContainer;
    const game::ViewFurniture piece{world::kChestContentId, cell.column, cell.row};
    const std::string key = game::FurnitureKey().of(piece);
    if (open_ != nullptr && key_ == key) {
        return;
    }
    const world::NpcDef* def = npcs_.find(world::kChestContentId);
    if (def == nullptr || !def->isContainer()) {
        return;
    }
    open_ = def;
    key_ = key;
    session_.open(key);
}

bool ContainerModal::isOpen() const { return open_ != nullptr; }

void ContainerModal::close() {
    if (open_ == nullptr) {
        return;
    }
    client_.sendCommand(protocol::CloseContainerMessage{});
    props_.reset(key_);
    open_ = nullptr;
    session_.close();
}

bool ContainerModal::ready(const int iteration) const {
    return open_ != nullptr && props_.isOpen(key_, iteration);
}

world::PixelBox ContainerModal::panel() const {
    const world::GridSpan grid = open_->container;
    return inventory_.centeredBox(context_.width(), context_.height(), grid.columns, grid.rows);
}

bool ContainerModal::overClose(const world::PixelPoint& point, const int iteration) const {
    return ready(iteration) && npcs_.closeButton().contains(panel(), point);
}

bool ContainerModal::requestClose(const int iteration) {
    if (!ready(iteration)) {
        return false;
    }
    client_.sendCommand(protocol::CloseContainerMessage{});
    // El cierre visual espera la confirmación de la fuente, igual que la apertura.
    return true;
}

bool ContainerModal::dismiss(const int iteration) { return requestClose(iteration); }

void ContainerModal::update(const ModalFrame& frame) {
    if (!ready(frame.iteration)) {
        return;
    }
    const world::PixelPoint mouse{input_.mousePosition().x, input_.mousePosition().y};
    if (session_.hover(mouse, panel(), open_->container, frame.state)) {
        audio_.play(sdl::SoundId::ToolSwitch);
    }
}

void ContainerModal::onClick(const game::PointerClick& click, const ModalFrame& frame) {
    const world::PixelPoint point{click.x, click.y};
    if (overClose(point, frame.iteration)) {
        requestClose(frame.iteration);
        return;
    }
    if (!ready(frame.iteration)) {
        return;
    }
    const std::optional<game::ContainerTransfer> transfer = session_.click(
            point, panel(), open_->container, frame.state, context_.width(), context_.height());
    if (transfer.has_value()) {
        client_.requestTransfer(*transfer);
    }
}

bool ContainerModal::overControl(const world::PixelPoint& point, const ModalFrame& frame) const {
    if (overClose(point, frame.iteration)) {
        return true;
    }
    return ready(frame.iteration) &&
           session_.overItem(point, panel(), open_->container, frame.state, context_.width(),
                             context_.height());
}

void ContainerModal::draw(const ModalFrame& frame) {
    // Mismo panel que el inventario con la grilla del contenedor: aparece
    // cuando el cofre terminó de abrirse. Los slots los manda la vista.
    if (!ready(frame.iteration)) {
        return;
    }
    const world::GridSpan grid = open_->container;
    const world::PixelBox box = panel();
    inventoryHud_.drawGrid(box, grid.columns, grid.rows, frame.state.containerSlots,
                           session_.selected());
    closeButton_.draw(npcs_.closeButton(), box);
}

}  // namespace core
