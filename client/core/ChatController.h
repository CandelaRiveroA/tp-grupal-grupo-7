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

class ChatController {
public:
    ChatController(sdl::InputManager& input, sdl::SdlContext& context, sdl::TextRenderer& text,
                   game::GameClient& client, const world::ChatLayout& layout);

    void observe(const game::LocalWorldView& state, int iteration);

    bool handle(const game::InputCommand& command);

    bool isOpen() const;

    void close();

    void closeIfOpen();

    void draw(const game::LocalWorldView& state, int iteration);

private:
    using CommandHandler = void (ChatController::*)();

    void open();

    void submit();

    void eraseLastCodepoint();

    sdl::InputManager& input_;
    sdl::SdlContext& context_;
    game::GameClient& client_;
    sdl::ChatPainter painter_;

    std::map<game::InputCommand::Kind, CommandHandler> handlers_;

    std::string text_;

    int seenVersion_ = 0;
    int previewUntilTick_ = -1;
};

}  // namespace core
