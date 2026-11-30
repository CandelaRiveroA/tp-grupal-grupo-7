#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include "server/match_persistence.h"
#include "server/matches_monitor.h"
#include "world_model/WorldRepository.h"

TEST(SaveListingTest, FiltraUsuarioYColocaSuPersonajePrimero) {
    const auto directory = std::filesystem::temp_directory_path() /
            ("taller_save_listing_" + std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(directory);
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup() { std::filesystem::remove_all(path); }
    } cleanup{directory};
    std::ofstream file(directory / "ABC.toml");
    file << R"([meta]
code_match = "ABC"
world_name = "ad"
day = 4
[[players]]
username = "otro"
character_name = "Otro"
[[players]]
username = "awitah"
character_name = "Diego"
gold = 912
[players.appearance]
hair = 3
)";
    file.close();
    const MatchPersistence persistence(directory);
    EXPECT_TRUE(persistence.list_for("ausente").empty());
    const auto saves = persistence.list_for("awitah");
    ASSERT_EQ(saves.size(), 1u);
    EXPECT_EQ(saves.front().codeMatch, "ABC");
    EXPECT_EQ(saves.front().gold, 912u);
    EXPECT_EQ(saves.front().inGameDate, "Día 4");
    ASSERT_EQ(saves.front().players.size(), 2u);
    EXPECT_EQ(saves.front().players.front().name, "Diego");
    EXPECT_EQ(saves.front().players.front().appearance.hair, 3);
}


TEST(SaveListingTest, RetomarPorCodigoReconstruyeElMundoYElJugadorGuardado) {
    const auto directory = std::filesystem::temp_directory_path() /
            ("taller_save_resume_" + std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup() { std::filesystem::remove_all(path); }
    } cleanup{directory};
    const worldmodel::WorldRepository repository(TALLER_WORLDS_DIR);
    World world(repository.load("ad"));
    const auto bed = world.cabin_bed(1);
    Player player(1, bed.second.first, bed.second.second, bed.first,
                  bed.first, bed.second.first, bed.second.second);
    player.set_gold(912);
    const auto data = MatchPersistence::snapshot_player("awitah", "Diego", 1, player);
    const MatchPersistence persistence(directory);
    persistence.save("ABC", "ad", world, {{"awitah", data}});

    World restored(repository.load("ad"));
    const auto loaded = persistence.load("ABC", restored);
    ASSERT_EQ(loaded.players.size(), 1u);
    Player returning(2, 0, 0);
    MatchPersistence::restore_player(loaded.players.at("awitah"), returning);
    EXPECT_EQ(returning.get_gold(), 912);
    EXPECT_EQ(returning.get_home_scene(), bed.first);

    ServerOutputMonitor output;
    MatchesMonitor matches(output, TALLER_WORLDS_DIR, directory.string());
    const auto saves = matches.savedMatchesFor("awitah");
    ASSERT_EQ(saves.size(), 1u);
    EXPECT_EQ(saves.front().maxPlayers, 1u);
    auto statuses = std::make_shared<Queue<ServerMessage>>();
    const auto seat = matches.join("ABC", "awitah", "Diego", statuses, {});
    EXPECT_EQ(seat.status, LobbyStatus::Ok);
    if (seat.status == LobbyStatus::Ok) matches.leave("ABC", seat.player_id);
    matches.closeAll();
}
