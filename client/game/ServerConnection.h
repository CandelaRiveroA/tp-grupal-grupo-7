#pragma once

#include <string>

#include "common/common_command.h"
#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "common/common_queue.h"
#include "common/common_server_status.h"
#include "common/common_socket.h"

#include "client_receiver.h"
#include "client_sender.h"

namespace game {

// La conexión con el servidor: el socket y los dos hilos que envían y
// reciben. Al destruirse corta el socket y espera a los hilos (RAII).
class ServerConnection {
public:
    explicit ServerConnection(Socket&& socket);
    ~ServerConnection();

    ServerConnection(const ServerConnection&) = delete;
    ServerConnection& operator=(const ServerConnection&) = delete;

    // Primer mensaje del servidor: quién soy y qué mundo es.
    ServerWelcome receiveWelcome();

    // Lee el primer lote completo (Reset…SyncEnd) y lo deja en la cola de
    // mensajes sin aplicarlo, junto con lo previo (por ejemplo DayEnd al
    // unirse durante el despertar). Devuelve el mapa del lote.
    std::string receiveInitialBatch();

    // Arranca los hilos de envío y recepción.
    void start();

    // Encola un comando. Desconectado no hace nada; si la cola está llena
    // o cerrada, desconecta.
    void send(const protocol::ClientMessage& message);

    // Saca el próximo mensaje recibido, si hay.
    bool tryReceive(ServerMessage& message);

    bool connected() const;

    // Corta la conexión en orden: detiene los hilos, cierra las colas y el
    // socket. Llamarlo de nuevo no hace nada.
    void disconnect();

private:
    Socket socket_;
    ProtocolSender sender_;
    ProtocolReceiver receiver_;
    Queue<protocol::ClientMessage> commands_;
    Queue<ServerMessage> messages_;
    ClientSender clientSender_;
    ClientReceiver clientReceiver_;
    bool started_ = false;
    bool disconnected_ = false;
};

}  // namespace game
