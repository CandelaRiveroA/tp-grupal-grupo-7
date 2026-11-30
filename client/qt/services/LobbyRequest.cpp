#include "LobbyRequest.h"

#include <QMetaObject>
#include <QObject>
#include <Qt>
#include <exception>
#include <utility>

#include <sys/socket.h>

LobbyRequest::~LobbyRequest() { cancel(); }

LobbyRequest::Tracking::Tracking(LobbyRequest& request, Socket& socket): request_(request) {
    request_.track(socket);
}

LobbyRequest::Tracking::~Tracking() { request_.untrack(); }

void LobbyRequest::start(std::function<void()> job) {
    cancel();
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        cancelled_ = false;
    }
    worker_ = std::thread(std::move(job));
}

void LobbyRequest::track(Socket& socket) {
    const std::lock_guard<std::mutex> lock(mutex_);
    active_ = &socket;
    // cancel() llegó antes que el socket: se corta apenas existe.
    if (cancelled_) {
        shutdownActive();
    }
}

void LobbyRequest::untrack() {
    const std::lock_guard<std::mutex> lock(mutex_);
    active_ = nullptr;
}

void LobbyRequest::cancel() {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        cancelled_ = true;
        shutdownActive();
    }
    if (worker_.joinable()) {
        worker_.join();
    }
}

void LobbyRequest::reply(QObject* target, std::function<void()> emitSignal) const {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (cancelled_) {
            return;
        }
    }
    QMetaObject::invokeMethod(target, std::move(emitSignal), Qt::QueuedConnection);
}

void LobbyRequest::shutdownActive() {
    if (active_ == nullptr) {
        return;
    }
    try {
        active_->shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // El servidor ya cerró: el hilo termina solo.
    }
}
