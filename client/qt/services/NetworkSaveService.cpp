#include "NetworkSaveService.h"

#include <exception>
#include <utility>
#include <vector>

#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "common/common_socket.h"
#include "core/Constants.h"

NetworkSaveService::NetworkSaveService(QObject* parent): SaveService(parent) {}

void NetworkSaveService::requestSaves(const std::string& username) {
    request_.start([this, username]() { fetchSaves(username); });
}

// shortcut: el servidor no borra guardados todavía; sumar el pedido cuando el protocolo lo tenga.
void NetworkSaveService::deleteSave(std::uint32_t) { emit deleteFailed(ServiceError::Network); }

void NetworkSaveService::cancelPending() { request_.cancel(); }

bool NetworkSaveService::canDelete() const { return false; }

void NetworkSaveService::fetchSaves(const std::string& username) {
    try {
        Socket socket(core::kServerHost, core::kServerPort);
        const LobbyRequest::Tracking tracking(request_, socket);
        socket.set_receive_timeout(core::kLobbyTimeoutSeconds);
        ProtocolSender sender(socket);
        ProtocolReceiver receiver(socket);
        sender.send_match_request(MatchRequest{MatchRequestType::ListSaves, "", "", username, "",
                                               CharacterAppearance{}});
        std::vector<SaveSummary> saves = receiver.receive_save_list();
        request_.reply(this, [this, saves = std::move(saves)]() { emit savesReady(saves); });
    } catch (const std::exception&) {
        request_.reply(this, [this]() { emit savesFailed(ServiceError::Network); });
    }
}
