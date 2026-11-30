#include <chrono>
#include <filesystem>
#include <future>
#include <memory>
#include <gtest/gtest.h>

#include "matches_monitor.h"
#include "server_receiver.h"
#include "protocol/mock_socket.h"
#include "world_model/WorldRepository.h"

namespace {
class SavedRoom {
public:
    std::filesystem::path directory = std::filesystem::temp_directory_path() /
        ("taller_reserved_" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    ~SavedRoom() { std::filesystem::remove_all(directory); }
    void save(bool twoMembers = true, bool duplicateNames = false) {
        World world(worldmodel::WorldRepository(TALLER_WORLDS_DIR).load("ad2"));
        std::map<std::string, SavedPlayerData> players;
        for (uint8_t k = 1; k <= (twoMembers ? 2 : 1); ++k) {
            const auto bed = world.cabin_bed(k);
            Player player(k, bed.second.first, bed.second.second, bed.first,
                          bed.first, bed.second.first, bed.second.second);
            const std::string user = k == 1 ? "alice" : "bob";
            const std::string name = k == 1 || duplicateNames ? "Ana" : "Beto";
            players[user] = MatchPersistence::snapshot_player(user, name, k, player);
        }
        MatchPersistence(directory).save("ROOM", "ad2", world, players);
    }
};
}

TEST(SelectedAuditFixesTest, ReservaParaLasBajasCuandoSeSaturaLaEntrada) {
    MockSocket socket;
    socket.set_input({5, 5, 5});  // Wake: solo un byte por comando.
    ProtocolReceiver protocol(socket);
    Queue<MatchEvent> events(6);
    Queue<ServerMessage> statuses;
    ServerReceiver receiver(protocol, events, 1, statuses);
    receiver.start();
    receiver.join();
    EXPECT_TRUE(receiver.failed());
    EXPECT_THROW(statuses.try_push(ServerGold{1}), ClosedQueue);
    // Dos comandos ocupan el cupo normal; las cuatro bajas todavía entran.
    for (uint8_t id = 1; id <= 4; ++id) EXPECT_TRUE(events.try_push(MatchEvent(PlayerLeft{id})));
    EXPECT_FALSE(events.try_push(MatchEvent(PlayerLeft{5})));
}

TEST(SelectedAuditFixesTest, ChatDemasiadoLargoSeRechazaAntesDeLeerSuContenido) {
    MockSocket socket;
    socket.set_input({6, 1, 1});  // Chat, longitud 257, sin payload.
    ProtocolReceiver protocol(socket);
    EXPECT_THROW(protocol.receive_command(), std::length_error);
}

TEST(SelectedAuditFixesTest, ReutilizaIdLibreDuranteMasDe256Reconexiones) {
    ServerOutputMonitor output;
    MatchesMonitor matches(output);
    auto host = std::make_shared<Queue<ServerMessage>>();
    EXPECT_EQ(matches.create("IDS", "ad2", "host", "Host", host).status, LobbyStatus::Ok);
    for (int i = 0; i < 260; ++i) {
        auto statuses = std::make_shared<Queue<ServerMessage>>();
        const auto seat = matches.join("IDS", "guest", "Guest", statuses);
        EXPECT_EQ(seat.status, LobbyStatus::Ok);
        if (seat.status != LobbyStatus::Ok) break;
        EXPECT_EQ(seat.player_id, 2);
        matches.leave("IDS", seat.player_id);
        statuses->wait_closed();
    }
    matches.closeAll();
}

TEST(SelectedAuditFixesTest, VisitanteNoOcupaLaCabanaDeUnMiembroGuardado) {
    SavedRoom room;
    room.save();
    ServerOutputMonitor output;
    MatchesMonitor matches(output, TALLER_WORLDS_DIR, room.directory.string());
    auto out = std::make_shared<Queue<ServerMessage>>();
    EXPECT_EQ(matches.join("ROOM", "visitor", "Visitante", out).status, LobbyStatus::Full);
    EXPECT_EQ(matches.join("ROOM", "alice", "Ana", out).status, LobbyStatus::Ok);
    EXPECT_EQ(matches.join("ROOM", "bob", "Beto", std::make_shared<Queue<ServerMessage>>()).status,
              LobbyStatus::Ok);
    matches.closeAll();
}

TEST(SelectedAuditFixesTest, NombreRestauradoSeValidaYSePublicaComoNombreEfectivo) {
    SavedRoom room;
    room.save(false);
    ServerOutputMonitor output;
    MatchesMonitor matches(output, TALLER_WORLDS_DIR, room.directory.string());
    EXPECT_EQ(matches.join("ROOM", "visitor", "Ana", std::make_shared<Queue<ServerMessage>>()).status,
              LobbyStatus::CharacterNameTaken);
    EXPECT_EQ(matches.join("ROOM", "visitor", "Bea", std::make_shared<Queue<ServerMessage>>()).status,
              LobbyStatus::Ok);
    auto out = std::make_shared<Queue<ServerMessage>>();
    const auto seat = matches.join("ROOM", "alice", "Bea", out);
    EXPECT_EQ(seat.status, LobbyStatus::Ok);  // El nombre efectivo es Ana, no Bea.
    matches.closeAll();
    bool found = false;
    try {
        ServerMessage message{ServerReset{}};
        while (out->try_pop(message)) {
            if (auto* name = std::get_if<ServerPlayerName>(&message)) {
                if (name->player_id == seat.player_id) {
                    EXPECT_EQ(name->characterName, "Ana");
                    found = true;
                }
            }
        }
    } catch (const ClosedQueue&) {}
    EXPECT_TRUE(found);
}

TEST(SelectedAuditFixesTest, PedidoConOtroNombreNoEvitaLaColisionDelNombreRestaurado) {
    SavedRoom room;
    room.save(true, true);
    ServerOutputMonitor output;
    MatchesMonitor matches(output, TALLER_WORLDS_DIR, room.directory.string());
    EXPECT_EQ(matches.join("ROOM", "alice", "Ana", std::make_shared<Queue<ServerMessage>>()).status,
              LobbyStatus::Ok);
    EXPECT_EQ(matches.join("ROOM", "bob", "Bea", std::make_shared<Queue<ServerMessage>>()).status,
              LobbyStatus::CharacterNameTaken);
    matches.closeAll();
}
