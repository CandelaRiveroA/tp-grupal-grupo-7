#include "core/SleepFlow.h"

#include "common/common_command.h"
#include "game/GameClient.h"
#include "game/PlayerController.h"
#include "sdl/context/SdlContext.h"
#include "sdl/input/InputManager.h"
#include "sdl/render/PanelPainter.h"
#include "world/InventoryLayout.h"
#include "world/PromptLayout.h"
#include "world/WorldConstants.h"

namespace core {

SleepFlow::SleepFlow(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                     const world::InventoryLayout& inventory, const world::PromptLayout& layout,
                     sdl::ButtonPainter& buttons, const sdl::InputManager& input,
                     game::GameClient& client, game::PlayerController& player, PopupStack& popups):
        context_(context),
        panel_(panel),
        inventory_(inventory),
        layout_(layout),
        input_(input),
        client_(client),
        player_(player),
        popups_(popups),
        painter_(text, layout, buttons),
        state_(),
        answers_{
                {game::PopupView::Question, &SleepFlow::answerQuestion},
                {game::PopupView::GiftOffer, &SleepFlow::answerGiftOffer},
                {game::PopupView::GiftReceived, &SleepFlow::answerGiftReceived},
        } {}

bool SleepFlow::modal() const { return state_.modal(); }

void SleepFlow::showGiftOffer() { state_.showGiftOffer(); }

world::PixelBox SleepFlow::box() const {
    return inventory_.centeredBox(context_.width(), context_.height(), layout_.grid.columns,
                                  layout_.grid.rows);
}

void SleepFlow::onDayEnded() {
    voted_ = false;
    woke_ = false;
    dayEnding_ = true;
    popups_.closeAll();
    state_.hide();
}

void SleepFlow::onDayChanged(const game::LocalWorldView& state) {
    dayEnding_ = false;
    // Sin esto, el primer tick libre lo trataría como un cambio nuevo y
    // reabriría "Esperando al resto de jugadores...".
    lastSleeping_ = state.sleep.sleeping;
    lastTotal_ = state.sleep.total;
}

void SleepFlow::observe(const game::LocalWorldView& state) {
    // Sueño: el server manda el aviso (ServerSleep) solo al cambiar, así
    // que se reacciona a la transición y no a cada tick. Muerto (vida o
    // energía): el server lo da por aceptado en la cama y no puede
    // levantarse, así que espera sin pregunta y sin cancelar.
    const bool localDied =
            (state.playerMaxHealth > 0 && state.playerHealth == 0) || state.playerFainted;
    state_.setWaitingCancelable(!localDied);
    if (!dayEnding_ && (state.sleep.sleeping != lastSleeping_ || state.sleep.total != lastTotal_)) {
        lastSleeping_ = state.sleep.sleeping;
        lastTotal_ = state.sleep.total;
        popups_.closeAll();
        if (lastSleeping_ == 0) {
            voted_ = false;
        }
        state_.showSleepState(lastSleeping_, lastTotal_, voted_, localDied);
    }
    // Murió con la pregunta abierta (sin flanco de sueño): la pregunta
    // salta al avance, que es lo que el server ya registró.
    if (localDied && state_.view() == game::PopupView::Question) {
        voted_ = true;
        state_.showWaiting(lastSleeping_, lastTotal_);
    }
    // Llegó un pedido de regalo (ServerGiftRequest): abre el aviso del
    // receptor con el nombre del emisor y guarda a quién se le contesta.
    if (state.giftRequest.has_value()) {
        popups_.closeAll();
        pendingGiftSenderId_ = state.giftRequest->senderId;
        state_.showGiftReceived(state.giftRequest->senderName);
    }
    // El receptor contestó MI oferta (acepte o rechace): se cierra la
    // espera. Solo si sigue abierta: la respuesta puede llegar tarde,
    // después de cancelar a mano.
    if (state.giftAnswered && state_.view() == game::PopupView::GiftWaiting) {
        state_.hide();
    }
}

void SleepFlow::holdNextDay(const std::vector<game::PointerClick>& clicks) {
    if (!woke_) {
        state_.showNextDay();
    }
    for (const game::PointerClick& click: clicks) {
        if (woke_ || !overOk(world::PixelPoint{click.x, click.y})) {
            continue;
        }
        // OK: el server espera a que despierten todos; el negro se suelta
        // cuando llega ServerDay.
        woke_ = true;
        state_.hide();
        client_.sendCommand(protocol::WakeMessage{});
        break;
    }
}

bool SleepFlow::onClick(const game::PointerClick& click) {
    const world::PixelPoint point{click.x, click.y};
    const game::PopupView view = state_.view();
    const world::PromptCopy& prompt = layout_.prompt(state_.promptId());
    // El botón de cancelar de los avisos de espera (sueño y regalo) usa el
    // botón del layout. Cancelar el regalo solo cierra a nivel dibujo: la
    // consecuencia la decidirá el server.
    const bool cancelShown = view == game::PopupView::GiftWaiting ||
                             (view == game::PopupView::Waiting && state_.waitingCancelable());
    if (cancelShown && !prompt.button.empty() && layout_.buttonAt(prompt.button, box(), point)) {
        if (view == game::PopupView::Waiting) {
            client_.sendCommand(protocol::SleepMessage{false});
            voted_ = false;
        }
        state_.hide();
        return true;
    }
    // Las preguntas usan las MISMAS cajas que se dibujan.
    if (view == game::PopupView::Hidden || prompt.options.empty()) {
        return false;
    }
    const int option = layout_.optionAt(box(), point, prompt);
    if (option < 0) {
        return false;
    }
    const auto answer = answers_.find(view);
    if (answer != answers_.end()) {
        (this->*(answer->second))(option);
    }
    return true;
}

void SleepFlow::answerQuestion(const int option) {
    voted_ = option == 0;
    client_.sendCommand(protocol::SleepMessage{voted_});
    if (voted_) {
        state_.showWaiting(lastSleeping_, lastTotal_);
    } else {
        state_.hide();
    }
}

void SleepFlow::answerGiftOffer(const int option) {
    // Sí manda la intención (Take con la mano, igual que cualquier
    // interact): el server dispara el pedido de regalo hacia el otro
    // jugador. No: solo cierra.
    if (option == 0) {
        player_.interact();
        state_.showGiftWaiting();
    } else {
        state_.hide();
    }
}

void SleepFlow::answerGiftReceived(const int option) {
    // La respuesta va al emisor del pedido (si el aviso no lo abrió la
    // red, no hay a quién contestarle).
    state_.hide();
    if (pendingGiftSenderId_.has_value()) {
        client_.sendCommand(protocol::GiftResponseMessage{*pendingGiftSenderId_, option == 0});
        pendingGiftSenderId_.reset();
    }
}

bool SleepFlow::overOk(const world::PixelPoint& point) const {
    return layout_.buttonAt(world::kPromptOkButton, box(), point);
}

bool SleepFlow::overControl(const world::PixelPoint& point) const {
    const world::PromptCopy& prompt = layout_.prompt(state_.promptId());
    if (!prompt.options.empty()) {
        return layout_.optionAt(box(), point, prompt) >= 0;
    }
    if (!prompt.button.empty() &&
        (state_.view() != game::PopupView::Waiting || state_.waitingCancelable())) {
        return layout_.buttonAt(prompt.button, box(), point);
    }
    return false;
}

void SleepFlow::draw() {
    // La figura del inventario (marco + cuadros) y, encima, el contenido
    // que diga PopupState. La opción hovereada se resuelve con las MISMAS
    // cajas que se dibujan (PromptLayout).
    if (state_.view() == game::PopupView::Hidden) {
        return;
    }
    const world::PixelBox panel = box();
    panel_.drawPanel(panel, layout_.grid.columns, layout_.grid.rows);
    const world::PixelPoint mouse{input_.mousePosition().x, input_.mousePosition().y};
    const world::PromptCopy& prompt = layout_.prompt(state_.promptId());
    const int hovered = prompt.options.empty() ? -1 : layout_.optionAt(panel, mouse, prompt);
    painter_.draw(state_, hovered, panel);
}

}  // namespace core
