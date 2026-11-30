#pragma once

#include <functional>
#include <mutex>
#include <thread>

#include "common/common_socket.h"

class QObject;

// Pedido del lobby en su propio hilo. cancel() corta el socket en vuelo (shutdown),
// así el join no espera el timeout del servidor.
// shortcut: no corta un connect bloqueado a un host inalcanzable; sumar timeout en Socket.
class LobbyRequest {
public:
    LobbyRequest() = default;
    ~LobbyRequest();

    LobbyRequest(const LobbyRequest&) = delete;
    LobbyRequest& operator=(const LobbyRequest&) = delete;

    // Cancela el pedido anterior (si lo hay) y corre job en un hilo nuevo.
    void start(std::function<void()> job);
    // Corta el pedido en vuelo y espera a que su hilo termine.
    void cancel();
    // Desde el hilo: emite la respuesta en el hilo de target. Un pedido
    // cortado no responde.
    void reply(QObject* target, std::function<void()> emitSignal) const;

    // Desde el hilo: mientras viva, cancel() puede cortar ese socket.
    // Declararlo después del socket, así se suelta antes de destruirlo.
    class Tracking {
    public:
        Tracking(LobbyRequest& request, Socket& socket);
        ~Tracking();
        Tracking(const Tracking&) = delete;
        Tracking& operator=(const Tracking&) = delete;

    private:
        LobbyRequest& request_;
    };

private:
    std::thread worker_;
    mutable std::mutex mutex_;
    Socket* active_ = nullptr;
    bool cancelled_ = false;

    void track(Socket& socket);
    void untrack();
    void shutdownActive();
};
