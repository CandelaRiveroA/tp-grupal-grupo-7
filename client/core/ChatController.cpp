#include "core/ChatController.h"

#include <utf8.h>

#include "core/Constants.h"
#include "game/GameClient.h"
#include "sdl/context/SdlContext.h"
#include "sdl/input/InputManager.h"
#include "sdl/render/TextRenderer.h"

namespace core {

ChatController::ChatController(sdl::InputManager& input, sdl::SdlContext& context,
                               sdl::TextRenderer& text, game::GameClient& client,
                               const world::ChatLayout& layout):
        input_(input),
        context_(context),
        client_(client),
        painter_(context, text, layout),
        handlers_{
                {game::InputCommand::Kind::OpenChat, &ChatController::open},
                {game::InputCommand::Kind::ChatSubmit, &ChatController::submit},
                {game::InputCommand::Kind::ChatCancel, &ChatController::close},
        } {}

void ChatController::observe(const game::LocalWorldView& state, const int iteration) {
    if (input_.chatOpen()) {
        text_ += input_.takeText();
        // Tope del texto tipeado: un paste largo encarece el wrap.
        while (text_.size() > kChatMaxLength) {
            eraseLastCodepoint();
        }
        for (int i = input_.takeBackspaces(); i > 0; --i) {
            eraseLastCodepoint();
        }
    }
    // Llegó un mensaje: el preview arranca su cuenta desde acá.
    if (state.chatVersion != seenVersion_) {
        seenVersion_ = state.chatVersion;
        previewUntilTick_ = iteration + kChatPreviewTicks;
    }
}

bool ChatController::handle(const game::InputCommand& command) {
    const auto handler = handlers_.find(command.kind);
    if (handler == handlers_.end()) {
        return false;
    }
    (this->*(handler->second))();
    return true;
}

bool ChatController::isOpen() const { return input_.chatOpen(); }

void ChatController::open() {
    input_.setTextMode(true);
    context_.startTextInput();
}

void ChatController::submit() {
    if (text_.empty()) {
        close();
        return;
    }
    client_.sendChat(text_);
    text_.clear();
}

void ChatController::close() {
    text_.clear();
    input_.setTextMode(false);
    context_.stopTextInput();
}

void ChatController::closeIfOpen() {
    if (input_.chatOpen()) {
        close();
    }
}

void ChatController::draw(const game::LocalWorldView& state, const int iteration) {
    if (input_.chatOpen()) {
        painter_.drawOpen(text_, state.chatLog, (iteration / kChatBlinkTicks) % 2 == 0);
    } else if (iteration < previewUntilTick_) {
        painter_.drawPreview(state.chatLog);
    }
}

void ChatController::eraseLastCodepoint() {
    if (text_.empty()) {
        return;
    }
    auto it = text_.end();
    utf8::unchecked::prior(it);
    text_.erase(it, text_.end());
}

}  // namespace core
