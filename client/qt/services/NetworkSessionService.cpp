#include "NetworkSessionService.h"

#include <exception>
#include <unordered_map>
#include <utility>

#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "core/Constants.h"

namespace {

constexpr int kLobbyTimeoutSeconds = 60;

ServiceError serviceErrorFor(LobbyStatus status) {
    static const std::unordered_map<LobbyStatus, ServiceError> statusToError = {
            {LobbyStatus::NameTaken, ServiceError::GameNameTaken},
            {LobbyStatus::Full, ServiceError::GameFull},
            {LobbyStatus::UsernameTaken, ServiceError::UsernameTaken},
            {LobbyStatus::CharacterNameTaken, ServiceError::CharacterNameTaken}};

    auto it = statusToError.find(status);
    if (it != statusToError.end()) {
        return it->second;
    }

    return ServiceError::InvalidCode;
}

}  // namespace

NetworkSessionService::NetworkSessionService(QObject* parent): SessionService(parent) {}

NetworkSessionService::~NetworkSessionService() {
    if (worker_.joinable()) {
        worker_.join();
    }
}

void NetworkSessionService::createGame(const GameSelection& selection) {
    sendRequest(MatchRequest{MatchRequestType::Create, selection.gameName,
                             selection.worldName, selection.username, selection.characterName,
                             selection.appearance});
}

void NetworkSessionService::joinGame(const std::string& code, const std::string& username,
                                     const std::string& characterName,
                                     const CharacterAppearance& appearance) {
    sendRequest(MatchRequest{MatchRequestType::Join, code, "", username, characterName, appearance});
}

void NetworkSessionService::loadGame(const SaveSummary& save, const std::string& username) {
    if (save.players.empty() || save.codeMatch.empty()) {
        emit sessionFailed(ServiceError::SaveNotFound);
        return;
    }
    const auto& player = save.players.front();
    sendRequest(MatchRequest{MatchRequestType::Join, save.codeMatch, "", username,
                             player.name, player.appearance}, true);
}

std::optional<Socket> NetworkSessionService::takeConnection() {
    if (worker_.joinable()) {
        worker_.join();
    }
    std::optional<Socket> connection = std::move(connection_);
    connection_.reset();
    return connection;
}

void NetworkSessionService::discardConnection() {
    if (worker_.joinable()) {
        worker_.join();
    }
    connection_.reset();
}

void NetworkSessionService::sendRequest(const MatchRequest& request, bool loading) {
    discardConnection();
    worker_ = std::thread([this, request, loading]() { runRequest(request, loading); });
}

void NetworkSessionService::runRequest(const MatchRequest& request, bool loading) {
    try {
        Socket socket(core::kServerHost, core::kServerPort);
        socket.set_receive_timeout(kLobbyTimeoutSeconds);
        ProtocolSender sender(socket);
        ProtocolReceiver receiver(socket);
        sender.send_match_request(request);
        const LobbyStatus status = receiver.receive_lobby_status();
        if (status != LobbyStatus::Ok) {
            emit sessionFailed(loading && status == LobbyStatus::NotFound ?
                                       ServiceError::SaveNotFound : serviceErrorFor(status));
            return;
        }
        socket.set_receive_timeout(0);
        connection_.emplace(std::move(socket));
    } catch (const std::exception&) {
        emit sessionFailed(ServiceError::Network);
        return;
    }

    if (loading) {
        emit gameLoaded();
    } else if (request.type == MatchRequestType::Create) {
        emit gameCreated();
    } else {
        // El worldName real llega en ServerWelcome (leído por NetworkGameClient
        // al crear el cliente); Application::runGame lo prefiere al de session.
        emit gameJoined(request.codeMatch, "");
    }
}
