#include "client_receiver.h"

ClientReceiver::ClientReceiver(ProtocolReceiver& protocol, Queue<ServerMessage>& messages):
        protocol(protocol), messages(messages) {}

void ClientReceiver::execute() {
    while (should_keep_running()) {
        if (!messages.try_push(protocol.receive_server_message())) {
            throw std::runtime_error("Cola de entrada del cliente saturada.");
        }
    }
}
