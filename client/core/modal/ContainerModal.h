#pragma once

#include <string>

#include "core/modal/ModalPopup.h"
#include "game/ContainerSession.h"
#include "sdl/render/CloseButtonPainter.h"

namespace game {
class GameClient;
class PropAnimator;
}  // namespace game
namespace sdl {
class InputManager;
class InventoryHud;
class SdlContext;
}  // namespace sdl
namespace world {
class NpcCatalog;
struct NpcDef;
}  // namespace world

namespace core {

class SessionAudio;

// El contenedor abierto (cofre): la grilla con lo que manda la vista y su
// botón de cerrar. Aparece cuando el cofre terminó de abrirse y se cierra
// pidiéndole a la fuente de estado, igual que la apertura.
class ContainerModal: public ModalPopup {
public:
    ContainerModal(sdl::SdlContext& context, sdl::InventoryHud& inventoryHud,
                   const world::InventoryLayout& inventory, const world::NpcCatalog& npcs,
                   game::PropAnimator& props, game::GameClient& client,
                   const sdl::InputManager& input, SessionAudio& audio);

    // Sigue lo que dice la vista: abre el cofre que la fuente declara
    // abierto en esta escena y descarta el estado local si ya no lo está.
    void sync(const game::LocalWorldView& view, const std::string& sceneId);

    bool isOpen() const override;
    // Descarta el contenedor sin animar (cambio de escena, fin del día) y
    // avisa a la fuente.
    void close() override;
    // ESC: solo actúa cuando ya terminó de abrirse.
    bool dismiss(int iteration) override;
    void update(const ModalFrame& frame) override;
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
    void draw(const ModalFrame& frame) override;

private:
    // Terminó de abrirse (el cofre animó hasta el final).
    bool ready(int iteration) const;
    world::PixelBox panel() const;
    bool overClose(const world::PixelPoint& point, int iteration) const;
    bool requestClose(int iteration);

    sdl::SdlContext& context_;
    sdl::InventoryHud& inventoryHud_;
    const world::InventoryLayout& inventory_;
    const world::NpcCatalog& npcs_;
    game::PropAnimator& props_;
    game::GameClient& client_;
    const sdl::InputManager& input_;
    SessionAudio& audio_;
    game::ContainerSession session_;
    sdl::CloseButtonPainter closeButton_;
    // Definición del contenedor abierto (nullptr = ninguno).
    const world::NpcDef* open_ = nullptr;
    // Clave del cofre abierto en PropAnimator (game::FurnitureKey).
    std::string key_;
};

}  // namespace core
