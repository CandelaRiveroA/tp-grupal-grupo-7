#include "game/ServerConnection.h"

#include <exception>
#include <stdexcept>
#include <utility>
#include <variant>

#include <sys/socket.h>

#include "game/GameConstants.h"
#include "world/ConfigError.h"

namespace game {

ServerConnection::ServerConnection(Socket&& socket):
        socket_(std::move(socket)),
        sender_(socket_),
        receiver_(socket_),
        commands_(kMaxPendingCommands),
        messages_(kMaxPendingMessages),
        clientSender_(sender_, commands_),
        clientReceiver_(receiver_, messages_) {}

ServerConnection::~ServerConnection() {
    // Sin hilos arrancados (falló el primer lote) no hay nada que esperar.
    if (!started_) {
        commands_.close();
        return;
    }
    disconnect();
    clientSender_.join();
    clientReceiver_.join();
}

void ServerConnection::disconnect() {
    if (disconnected_) {
        return;
    }
    disconnected_ = true;
    clientSender_.stop();
    clientReceiver_.stop();
    commands_.close();
    messages_.close();
    try {
        socket_.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // El socket ya pudo haberse cerrado del otro lado: no hay más que cortar.
    }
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
        if (!messages_.try_push(std::move(message))) {
            throw std::runtime_error("Estado inicial demasiado grande.");
        }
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

void ServerConnection::send(const protocol::ClientMessage& message) {
    if (disconnected_) {
        return;
    }
    try {
        if (!commands_.try_push(message)) {
            disconnect();
        }
    } catch (const ClosedQueue&) {
        disconnect();
    }
}

bool ServerConnection::tryReceive(ServerMessage& message) {
    try {
        return messages_.try_pop(message);
    } catch (const ClosedQueue&) {
        return false;
    }
}

bool ServerConnection::connected() const {
    return !disconnected_ && !clientSender_.failed() && !clientReceiver_.failed();
}

}  // namespace game
