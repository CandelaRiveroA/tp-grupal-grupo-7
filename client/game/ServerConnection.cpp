#include "game/ServerConnection.h"

#include <exception>
#include <utility>
#include <variant>

#include <sys/socket.h>

#include "world/ConfigError.h"

namespace game {

ServerConnection::ServerConnection(Socket&& socket):
        socket_(std::move(socket)),
        sender_(socket_),
        receiver_(socket_),
        clientSender_(sender_, commands_),
        clientReceiver_(receiver_, messages_) {}

ServerConnection::~ServerConnection() {
    commands_.close();
    // Sin hilos arrancados (falló el primer lote) no hay nada que esperar.
    if (!started_) {
        return;
    }
    try {
        socket_.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {}
    clientSender_.join();
    clientReceiver_.join();
}

ServerWelcome ServerConnection::receiveWelcome() { return receiver_.receive_welcome(); }

std::string ServerConnection::receiveInitialBatch() {
    bool inBatch = false;
    std::string mapId;
    for (;;) {
        ServerMessage message = receiver_.receive_server_message();
        if (std::holds_alternative<ServerReset>(message)) {
            inBatch = true;
            mapId.clear();
        }
        if (inBatch) {
            if (const auto* map = std::get_if<ServerMapChange>(&message)) {
                mapId = map->mapId;
            }
        }
        const bool complete = inBatch && std::holds_alternative<ServerSyncEnd>(message);
        messages_.push(std::move(message));
        if (complete) {
            if (mapId.empty()) {
                throw world::ConfigError(world::ConfigErrorKind::MissingStructure, "mapId");
            }
            return mapId;
        }
    }
}

void ServerConnection::start() {
    clientSender_.start();
    clientReceiver_.start();
    started_ = true;
}

void ServerConnection::send(const protocol::ClientMessage& message) { commands_.push(message); }

bool ServerConnection::tryReceive(ServerMessage& message) { return messages_.try_pop(message); }

bool ServerConnection::connected() const {
    return !clientSender_.failed() && !clientReceiver_.failed();
}

}  // namespace game
