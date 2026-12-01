#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "core/modal/PopupStack.h"
#include "game/LocalWorldView.h"
#include "game/PointerClick.h"
#include "game/PopupState.h"
#include "sdl/render/PromptPainter.h"
#include "world/PixelBox.h"
#include "world/ScenePixelMapper.h"

namespace game {
class GameClient;
class PlayerController;
}  // namespace game
namespace sdl {
class ButtonPainter;
class InputManager;
class PanelPainter;
class SdlContext;
class TextRenderer;
}  // namespace sdl
namespace world {
class InventoryLayout;
class PromptLayout;
}  // namespace world

namespace core {

// Los avisos que mandan sobre el mundo y lo bloquean mientras esperan una
// respuesta: ir a dormir, el nuevo día y los regalos entre jugadores. Es
// dueño de su estado y del prompt; qué popups locales cierra cuando
// aparece uno lo resuelve el PopupStack que recibe.
class SleepFlow {
public:
    SleepFlow(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
              const world::InventoryLayout& inventory, const world::PromptLayout& layout,
              sdl::ButtonPainter& buttons, const sdl::InputManager& input, game::GameClient& client,
              game::PlayerController& player, PopupStack& popups);

    // Hay un aviso abierto: el mundo no recibe input.
    bool modal() const;

    // Click sobre otro jugador con algo transferible: ofrece el regalo.
    void showGiftOffer();

    // El server cerró el día: se cierra todo y se espera el OK de todos.
    void onDayEnded();

    // Llegó el día nuevo: lo que cambió en el sueño ya es historia.
    void onDayChanged(const game::LocalWorldView& state);

    // Reacciona a los cambios que manda la fuente: sueño, muerte y regalos.
    void observe(const game::LocalWorldView& state);

    // Fundido sostenido en negro: muestra el popup del nuevo día y atiende
    // su botón OK (los clicks recibidos son los del tick).
    void holdNextDay(const std::vector<game::PointerClick>& clicks);

    // Click con un aviso abierto. Devuelve true si cayó sobre su botón de
    // cancelar o una de sus opciones.
    bool onClick(const game::PointerClick& click);

    // ¿El puntero está sobre algo apretable del aviso (o de su OK)?
    bool overControl(const world::PixelPoint& point) const;
    bool overOk(const world::PixelPoint& point) const;

    void draw();

private:
    world::PixelBox box() const;
    void answerQuestion(int option);
    void answerGiftOffer(int option);
    void answerGiftReceived(int option);

    sdl::SdlContext& context_;
    sdl::PanelPainter& panel_;
    const world::InventoryLayout& inventory_;
    const world::PromptLayout& layout_;
    const sdl::InputManager& input_;
    game::GameClient& client_;
    game::PlayerController& player_;
    PopupStack& popups_;
    sdl::PromptPainter painter_;
    game::PopupState state_;
    // Sueño: último aviso recibido y si el jugador ya votó Sí en esta noche.
    int lastSleeping_ = 0;
    int lastTotal_ = 0;
    bool voted_ = false;
    // Día terminado: ya apretó OK y espera a que despierten los demás.
    bool woke_ = false;
    // Entre ServerDayEnd y ServerDay: el día terminó y se espera el OK de
    // todos. El sueño ya no cuenta (el popup de espera no puede reabrirse).
    bool dayEnding_ = false;
    // A quién se le contesta el pedido de regalo recibido.
    std::optional<std::uint8_t> pendingGiftSenderId_;
    // Qué hace cada pregunta con la opción elegida.
    std::map<game::PopupView, void (SleepFlow::*)(int)> answers_;
};

}  // namespace core
