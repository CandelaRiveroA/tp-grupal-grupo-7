#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#ifndef MAX_JUGADORES
#define MAX_JUGADORES 4
#endif

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "common_match_request.h"
#include "common/model/draft/WorldSummary.h"
#include "common_queue.h"
#include "common_server_status.h"
#include "match.h"
#include "world_model/World.h"
#include "server_output_monitor.h"
#include "match_persistence.h"

struct MatchSeat {
    LobbyStatus status;
    uint8_t player_id;
    Queue<MatchEvent>* events;
    std::string worldName;
    uint8_t capacity = 1;
};

#define MAX_JUGADORES 4

class MatchesMonitor {
private:
    struct MatchEntry {
        Queue<MatchEvent> events{kMatchEventCapacity};
        Match match;
        uint8_t players = 0;
        uint8_t capacity = MAX_JUGADORES;
        std::string worldName;
        // TODO persistencia: el username identifica al usuario para sus partidas guardadas.
        std::map<uint8_t, std::string> usernames;
        std::map<uint8_t, std::string> characters;
        std::map<std::string, PlayerReservation> reservations;

        explicit MatchEntry(ServerOutputMonitor& output, worldmodel::World&& world,
                   std::string codeMatch, std::string worldName,
                   std::string savesDir, bool loadFromSave):
                match(events, output, std::move(world), std::move(codeMatch),
                      std::move(worldName), std::move(savesDir), loadFromSave),
                reservations(match.reserved_players()) {}
    };

    ServerOutputMonitor& output;
    std::string worldsDir;
    std::string savesDir;
    std::mutex mtx;
    std::map<std::string, std::unique_ptr<MatchEntry>> matches;

    uint8_t capacityFor(const worldmodel::World& world) const;
    std::optional<LobbyStatus> identityError(const std::string& username,
                                             const std::string& characterName) const;
    MatchSeat joinLocked(MatchEntry& entry, const std::string& username,
                         const std::string& characterName,
                         const std::shared_ptr<Queue<ServerMessage>>& statuses,
                         const CharacterAppearance& appearance);

public:
    explicit MatchesMonitor(ServerOutputMonitor& output,
                            const std::string& worldsDir = TALLER_WORLDS_DIR,
                            const std::string& savesDir = "saves");
    // TODO: CAmbiar por una define el saves
    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

    // La apariencia se guarda tal cual la manda el cliente (sin validar). Va
    // con default para no romper a los llamados que hoy no la mandan.
    MatchSeat create(const std::string& codeMatch, const std::string& worldName,
                     const std::string& username,
                     const std::string& characterName,
                     const std::shared_ptr<Queue<ServerMessage>>& statuses,
                     const CharacterAppearance& appearance = CharacterAppearance{});
    MatchSeat join(const std::string& codeMatch, const std::string& username,
                   const std::string& characterName,
                   const std::shared_ptr<Queue<ServerMessage>>& statuses,
                   const CharacterAppearance& appearance = CharacterAppearance{});
    std::vector<std::string> validWorldNames() const;
    std::vector<WorldSummary> validWorldSummaries() const;
    void leave(const std::string& codeMatch, uint8_t player_id);
    void closeAll();
    std::vector<SavedMatchSummary> savedMatches() const;
    std::vector<SaveSummary> savedMatchesFor(const std::string& username);
};

#endif
