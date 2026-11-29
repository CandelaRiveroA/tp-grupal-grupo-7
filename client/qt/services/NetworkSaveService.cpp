#include "NetworkSaveService.h"

#include <QMetaObject>
#include <exception>
#include <utility>
#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "common/common_socket.h"
#include "core/Constants.h"

NetworkSaveService::NetworkSaveService(QObject* parent) : SaveService(parent) {}
NetworkSaveService::~NetworkSaveService() {
    if (worker_.joinable()) worker_.join();
}
void NetworkSaveService::requestSaves(const std::string& username) {
    if (worker_.joinable()) worker_.join();
    worker_ = std::thread([this, username]() {
        try {
            Socket socket(core::kServerHost, core::kServerPort);
            socket.set_receive_timeout(60);
            ProtocolSender sender(socket);
            ProtocolReceiver receiver(socket);
            sender.send_match_request(MatchRequest{MatchRequestType::ListSaves, "", "", "",
                                                  username, "", CharacterAppearance{}});
            auto saves = receiver.receive_save_list();
            QMetaObject::invokeMethod(this, [this, saves = std::move(saves)]() mutable {
                emit savesReady(std::move(saves));
            }, Qt::QueuedConnection);
        } catch (const std::exception&) {
            QMetaObject::invokeMethod(this, [this]() { emit savesFailed(ServiceError::Network); },
                                      Qt::QueuedConnection);
        }
    });
}
void NetworkSaveService::deleteSave(std::uint32_t saveId) {
    // Borrar guardados del servidor queda fuera de esta conexión de carga.
    (void)saveId;
    emit deleteFailed(ServiceError::Network);
}
