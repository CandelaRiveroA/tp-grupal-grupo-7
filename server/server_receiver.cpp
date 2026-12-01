#include "server_receiver.h"

#include <optional>

ServerReceiver::ServerReceiver(ProtocolReceiver& protocol, Queue<MatchEvent>& events,
                               uint8_t player_id, Queue<ServerMessage>& statuses):
        protocol(protocol), events(events), player_id(player_id), statuses(statuses) {}

void ServerReceiver::execute() {
    try {
        while (should_keep_running()) {
            std::optional<protocol::ClientMessage> message = protocol.receive_command();
            if (!message.has_value()) {
                break;
            }

            if (!events.try_push(MatchEvent(PlayerMessage{player_id, message.value()}),
                                 kMatchLeaveReserve)) {
                throw std::runtime_error("Cola de entrada de la partida saturada.");
            }
        }
    } catch (...) {
        statuses.close();
        throw;
    }
    statuses.close();
}
