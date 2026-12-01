#include "client_handler.h"

#include <exception>
#include <string>
#include <utility>

#include <sys/socket.h>

namespace {
// Una salida lenta se desconecta en vez de acumular snapshots sin límite.
constexpr unsigned int kMaxPendingMessages = 8192;
}  // namespace

ClientHandler::ClientHandler(Socket&& client_socket, MatchesMonitor& matches,
                             ServerOutputMonitor& output):
        peer(std::move(client_socket)),
        matches(matches),
        output(output),
        statuses(std::make_shared<Queue<ServerMessage>>(kMaxPendingMessages)),
        protocol_sender(peer),
        protocol_receiver(peer),
        sender(protocol_sender, *statuses),
        peer_closed(false) {}

void ClientHandler::reportFailure(const Worker& worker) {
    if (!worker.failed() || !should_keep_running()) {
        return;
    }
    try {
        std::rethrow_exception(worker.exception());
    } catch (const std::exception& error) {
        output.printError("Error de comunicacion con cliente: ", error.what());
    }
}

void ClientHandler::run() {
    serve();
    statuses->close();
    closePeer();
    peer.close();
}

void ClientHandler::serve() {
    std::string codeMatch;
    MatchSeat seat{LobbyStatus::Invalid, 0, nullptr, {}};
    try {
        const MatchRequest request = protocol_receiver.receive_match_request();
        if (request.type == MatchRequestType::ListWorlds) {
            protocol_sender.send_world_list(matches.validWorldSummaries());
            return;
        }
        if (request.type == MatchRequestType::ListSaves) {
            protocol_sender.send_save_list(matches.savedMatchesFor(request.username));
            return;
        }
        codeMatch = request.codeMatch;
        seat = request.type == MatchRequestType::Create ?
                       matches.create(codeMatch, request.worldName, request.username,
                                      request.characterName, statuses, request.appearance) :
                       matches.join(codeMatch, request.username, request.characterName, statuses,
                                    request.appearance);
        protocol_sender.send_lobby_status(seat.status);
        if (seat.status != LobbyStatus::Ok) {
            return;
        }
        protocol_sender.send_welcome(ServerWelcome{seat.player_id, seat.worldName});
        protocol_sender.send_server_message(
                ServerSessionInfo{seat.capacity, seat.capacity > 1 ? codeMatch : std::string{}});
    } catch (const std::exception& error) {
        if (seat.status == LobbyStatus::Ok) {
            matches.leave(codeMatch, seat.player_id);
        }
        if (should_keep_running()) {
            output.printError("Error iniciando cliente: ", error.what());
        }
        return;
    }

    ServerReceiver receiver(protocol_receiver, *seat.events, seat.player_id, *statuses);
    sender.start();
    receiver.start();
    statuses->wait_closed();
    sender.stop();
    closePeer();
    receiver.join();

    matches.leave(codeMatch, seat.player_id);

    sender.join();

    reportFailure(receiver);
    reportFailure(sender);
}

void ClientHandler::closePeer() {
    const std::lock_guard<std::mutex> lock(peer_mutex);
    if (peer_closed)
        return;
    peer_closed = true;
    try {
        peer.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // El cliente ya se desconecto por su lado.
    }
}

void ClientHandler::stop() {
    Thread::stop();
    statuses->close();
    closePeer();
}
