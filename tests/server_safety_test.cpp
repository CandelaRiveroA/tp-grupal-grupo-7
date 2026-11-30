#include <algorithm>
#include <future>
#include <memory>
#include <thread>
#include <gtest/gtest.h>

#include "matches_monitor.h"
#include "protocol/mock_socket.h"
#include "server_sender.h"
#include "server_receiver.h"
#include "world_view.h"

TEST(ServerSafetyTest, CreateConcurrenteNoDuplicaUsername) {
    ServerOutputMonitor output;
    MatchesMonitor matches(output);
    std::promise<void> start;
    auto ready = start.get_future().share();
    auto create = [&](const std::string& code, const std::string& character) {
        ready.wait();
        return matches.create(code, "ad", "mismo_usuario", character,
                              std::make_shared<Queue<ServerMessage>>()).status;
    };
    auto a = std::async(std::launch::async, create, "concurrent_a", "Ana");
    auto b = std::async(std::launch::async, create, "concurrent_b", "Bea");
    start.set_value();
    const auto first = a.get();
    const auto second = b.get();
    EXPECT_TRUE((first == LobbyStatus::Ok && second == LobbyStatus::UsernameTaken) ||
                (second == LobbyStatus::Ok && first == LobbyStatus::UsernameTaken));
    matches.closeAll();
}

TEST(ServerSafetyTest, ColaLlenaSeCierraSinBloquearLosDemasJugadores) {
    ServerOutputMonitor output;
    MatchesMonitor matches(output);
    auto slow = std::make_shared<Queue<ServerMessage>>(1);
    auto healthy = std::make_shared<Queue<ServerMessage>>();
    const auto first = matches.create("backpressure", "ad2", "lento", "Ana", slow);
    EXPECT_EQ(first.status, LobbyStatus::Ok);
    auto closed = std::async(std::launch::async, [&]() { slow->wait_closed(); });
    const auto second = matches.join("backpressure", "rapido", "Bea", healthy);
    EXPECT_EQ(second.status, LobbyStatus::Ok);
    const auto state = closed.wait_for(std::chrono::seconds(3));
    EXPECT_EQ(state, std::future_status::ready);
    // Cleanup also wakes the waiter if the behavior regresses.
    slow->close();
    closed.get();
    matches.closeAll();
    bool hasSyncEnd = false;
    try {
        ServerMessage message{ServerReset{}};
        while (healthy->try_pop(message)) {
            hasSyncEnd |= std::holds_alternative<ServerSyncEnd>(message);
        }
    } catch (const ClosedQueue&) {}
    EXPECT_TRUE(hasSyncEnd);
}

TEST(ServerSafetyTest, CadaSnapshotIncluyeUnSoloMensajeDeOro) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));
    const auto messages = WorldView().sync(world, 1);
    EXPECT_EQ(std::count_if(messages.begin(), messages.end(), [](const ServerMessage& message) {
        return std::holds_alternative<ServerGold>(message);
    }), 1);
}

TEST(ServerSafetyTest, FinDelReceiverNotificaAlHandler) {
    MockSocket socket;
    ProtocolReceiver protocol(socket);
    Queue<MatchEvent> events;
    Queue<ServerMessage> statuses(2);
    ServerReceiver receiver(protocol, events, 1, statuses);
    receiver.start();
    receiver.join();
    EXPECT_THROW(statuses.try_push(ServerGold{1}), ClosedQueue);
}

TEST(ServerSafetyTest, FalloDelSenderNotificaAlHandler) {
    class BrokenSocket : public SocketIO {
    public:
        int sendall(const void*, unsigned int) override {
            throw std::runtime_error("Fallo de envio simulado");
        }
        int recvall(void*, unsigned int) override { return 0; }
    } socket;
    ProtocolSender protocol(socket);
    Queue<ServerMessage> statuses(2);
    statuses.push(ServerGold{1});
    ServerSender sender(protocol, statuses);
    sender.start();
    sender.join();
    EXPECT_TRUE(sender.failed());
    EXPECT_THROW(statuses.try_push(ServerGold{1}), ClosedQueue);
}
