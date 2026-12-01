#include "NetworkWorldService.h"

#include <exception>
#include <utility>
#include <vector>

#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "common/common_socket.h"
#include "core/Constants.h"

NetworkWorldService::NetworkWorldService(QObject* parent): QObject(parent) {}

void NetworkWorldService::requestWorlds() {
    request_.start([this]() { fetchWorlds(); });
}

void NetworkWorldService::cancel() { request_.cancel(); }

void NetworkWorldService::fetchWorlds() {
    try {
        Socket socket(core::kServerHost, core::kServerPort);
        const LobbyRequest::Tracking tracking(request_, socket);
        socket.set_receive_timeout(core::kLobbyTimeoutSeconds);
        ProtocolSender sender(socket);
        ProtocolReceiver receiver(socket);
        sender.send_world_list_request();
        std::vector<WorldSummary> summaries = receiver.receive_world_list();
        request_.reply(this,
                       [this, summaries = std::move(summaries)]() { emit worldsReady(summaries); });
    } catch (const std::exception&) {
        request_.reply(this, [this]() { emit worldsFailed(ServiceError::Network); });
    }
}
