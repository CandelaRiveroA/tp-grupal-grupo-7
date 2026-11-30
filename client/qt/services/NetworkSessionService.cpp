#include "NetworkSessionService.h"

#include <QTimer>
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
    sendRequest(MatchRequest{MatchRequestType::Create, selection.gameName, selection.gameName,
                             selection.worldName, selection.username, selection.characterName,
                             selection.appearance});
}

void NetworkSessionService::joinGame(const std::string& code, const std::string& username,
                                     const std::string& characterName,
                                     const CharacterAppearance& appearance) {
    sendRequest(MatchRequest{MatchRequestType::Join, code, "", "", username, characterName,
                             appearance});
}

void NetworkSessionService::loadGame(std::uint32_t) {
    // shortcut: el servidor no guarda partidas todavía, así que cargar siempre
    // falla; subir cuando el protocolo tenga guardados.
    QTimer::singleShot(0, this, [this]() { emit sessionFailed(ServiceError::SaveNotFound); });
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

void NetworkSessionService::sendRequest(const MatchRequest& request) {
    discardConnection();
    request_.start([this, request]() { runRequest(request); });
}

void NetworkSessionService::runRequest(const MatchRequest& request) {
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
            const ServiceError error = errorFor(status);
            request_.reply(this, [this, error]() { emit sessionFailed(error); });
            return;
        }
        socket.set_receive_timeout(0);
        connection_.emplace(std::move(socket));
    } catch (const std::exception&) {
        request_.reply(this, [this]() { emit sessionFailed(ServiceError::Network); });
        return;
    }

    if (request.type == MatchRequestType::Create) {
        request_.reply(this, [this]() { emit gameCreated(); });
    } else {
        // El worldName real llega en ServerWelcome (leído por NetworkGameClient
        // al crear el cliente); Application::runGame lo prefiere al de session.
        const std::string code = request.codeMatch;
        request_.reply(this, [this, code]() { emit gameJoined(code, ""); });
    }
}

ServiceError NetworkSessionService::errorFor(LobbyStatus status) const {
    const auto error = lobbyErrors_.find(status);
    return error != lobbyErrors_.end() ? error->second : ServiceError::InvalidCode;
}
