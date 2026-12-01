#pragma once

#include <map>
#include <string>

#include "game/InputCommand.h"
#include "game/LocalWorldView.h"
#include "sdl/render/ChatPainter.h"
#include "world/ChatLayout.h"

namespace game {
class GameClient;
}
namespace sdl {
class InputManager;
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace core {

// El chat del jugador: lo tipeado, abrir y cerrar el teclado de texto, el
// envío al servidor y el preview del historial. Dueño del buffer y de su
// painter; PlaySession solo le pasa el tick, los comandos y el dibujo.
class ChatController {
public:
    ChatController(sdl::InputManager& input, sdl::SdlContext& context, sdl::TextRenderer& text,
                   game::GameClient& client, const world::ChatLayout& layout);

    // Cada tick: lo tipeado y los backspaces entran al buffer, y un
    // mensaje nuevo arranca la cuenta del preview.
    void observe(const game::LocalWorldView& state, int iteration);

    // Corre el comando si es del chat (abrir, enviar, cancelar). Devuelve
    // true si lo consumió.
    bool handle(const game::InputCommand& command);

    bool isOpen() const;

    // Descarta lo tipeado y suelta el teclado.
    void close();

    // Lo mismo, pero solo si estaba abierto (los popups y las
    // transiciones lo cierran sin saber si el jugador lo usaba).
    void closeIfOpen();

    // Abierto: historial + tipeo (el cursor parpadea con el tick).
    // Cerrado: el preview atenuado, que se apaga solo.
    void draw(const game::LocalWorldView& state, int iteration);

private:
    using CommandHandler = void (ChatController::*)();

    void open();
    // Enter con texto lo manda y deja el chat ABIERTO; con la línea vacía
    // lo cierra, igual que ESC.
    void submit();

    // Borra el último caracter UTF-8 del buffer.
    void eraseLastCodepoint();

    sdl::InputManager& input_;
    sdl::SdlContext& context_;
    game::GameClient& client_;
    sdl::ChatPainter painter_;

    // Convención §4: tabla de comando a método, no cadena de if.
    std::map<game::InputCommand::Kind, CommandHandler> handlers_;

    // Texto tipeado; al Enter sale por client_.sendChat.
    std::string text_;
    // Última versión vista del historial: al cambiar, llegó un mensaje y
    // el preview se muestra hasta previewUntilTick_.
    int seenVersion_ = 0;
    int previewUntilTick_ = -1;
};

}  // namespace core
