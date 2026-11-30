#include "NetworkSessionService.h"

#include <exception>
#include <string>
#include <utility>

#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "core/Constants.h"

NetworkSessionService::NetworkSessionService(QObject* parent):
        SessionService(parent),
        lobbyErrors_({{LobbyStatus::NameTaken, ServiceError::GameNameTaken},
                      {LobbyStatus::Full, ServiceError::GameFull},
                      {LobbyStatus::UsernameTaken, ServiceError::UsernameTaken},
                      {LobbyStatus::CharacterNameTaken, ServiceError::CharacterNameTaken}}) {}

void NetworkSessionService::createGame(const GameSelection& selection) {
    sendRequest(MatchRequest{MatchRequestType::Create, selection.gameName, selection.worldName,
                             selection.username, selection.characterName, selection.appearance});
}

void NetworkSessionService::joinGame(const std::string& code, const std::string& username,
                                     const std::string& characterName,
                                     const CharacterAppearance& appearance) {
    sendRequest(
            MatchRequest{MatchRequestType::Join, code, "", username, characterName, appearance});
}

void NetworkSessionService::loadGame(const SaveSummary& save, const std::string& username) {
    if (save.players.empty() || save.codeMatch.empty()) {
        emit sessionFailed(ServiceError::SaveNotFound);
        return;
    }
    const auto& player = save.players.front();
    sendRequest(MatchRequest{MatchRequestType::Join, save.codeMatch, "", username, player.name,
                             player.appearance},
                true);
}

std::optional<Socket> NetworkSessionService::takeConnection() {
    std::optional<Socket> connection = std::move(connection_);
    connection_.reset();
    return connection;
}

void NetworkSessionService::discardConnection() {
    request_.cancel();
    connection_.reset();
}

void NetworkSessionService::sendRequest(const MatchRequest& request, bool loading) {
    discardConnection();
    request_.start([this, request, loading]() { runRequest(request, loading); });
}

void NetworkSessionService::runRequest(const MatchRequest& request, bool loading) {
    try {
        Socket socket(core::kServerHost, core::kServerPort);
        LobbyStatus status = LobbyStatus::Ok;
        {
            const LobbyRequest::Tracking tracking(request_, socket);
            socket.set_receive_timeout(core::kLobbyTimeoutSeconds);
            ProtocolSender sender(socket);
            ProtocolReceiver receiver(socket);
            sender.send_match_request(request);
            status = receiver.receive_lobby_status();
        }
        if (status != LobbyStatus::Ok) {
            const ServiceError error = errorFor(status, loading);
            request_.reply(this, [this, error]() { emit sessionFailed(error); });
            return;
        }
        socket.set_receive_timeout(0);
        connection_.emplace(std::move(socket));
    } catch (const std::exception&) {
        request_.reply(this, [this]() { emit sessionFailed(ServiceError::Network); });
        return;
    }

    if (loading) {
        request_.reply(this, [this]() { emit gameLoaded(); });
    } else if (request.type == MatchRequestType::Create) {
        request_.reply(this, [this]() { emit gameCreated(); });
    } else {
        // El worldName real llega en ServerWelcome (leído por NetworkGameClient
        // al crear el cliente); Application::runGame lo prefiere al de session.
        const std::string code = request.codeMatch;
        request_.reply(this, [this, code]() { emit gameJoined(code, ""); });
    }
}

ServiceError NetworkSessionService::errorFor(LobbyStatus status, bool loading) const {
    // Al retomar, un código desconocido significa que la partida ya no existe.
    if (loading && status == LobbyStatus::NotFound) {
        return ServiceError::SaveNotFound;
    }
    const auto error = lobbyErrors_.find(status);
    return error != lobbyErrors_.end() ? error->second : ServiceError::InvalidCode;
}
