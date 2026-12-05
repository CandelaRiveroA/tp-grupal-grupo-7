#include "matches_monitor.h"

#include <algorithm>
#include <utility>

#include "world_model/FormatError.h"
#include "world_model/MapObject.h"
#include "world_model/MapRules.h"
#include "world_model/WorldRepository.h"
#include "world_model/WorldValidator.h"

MatchesMonitor::MatchesMonitor(ServerOutputMonitor& output, const std::string& worldsDir,
                               const std::string& savesDir):
        output(output), worldsDir(worldsDir), savesDir(savesDir), config_(server_config()) {}

std::optional<LobbyStatus> MatchesMonitor::identityError(const std::string& username,
                                                         const std::string& characterName) const {
    if (username.empty() || username.size() > kMaxUsernameLength) {
        return LobbyStatus::Invalid;
    }
    if (characterName.empty() || characterName.size() > kMaxCharacterNameLength) {
        return LobbyStatus::Invalid;
    }
    for (const auto& match_entry: matches) {
        for (const auto& [id, taken]: match_entry.second->usernames) {
            if (taken == username) {
                return LobbyStatus::UsernameTaken;
            }
        }
    }
    return std::nullopt;
}

MatchSeat MatchesMonitor::joinLocked(MatchEntry& entry, const std::string& username,
                                     const std::string& characterName,
                                     const std::shared_ptr<Queue<ServerMessage>>& statuses,
                                     const CharacterAppearance& appearance) {
    const auto known = entry.reservations.find(username);
    const std::string effective_name =
            known != entry.reservations.end() && !known->second.character_name.empty() ?
                    known->second.character_name :
                    characterName;
    for (const auto& [id, taken]: entry.characters) {
        if (taken == effective_name) {
            return MatchSeat{LobbyStatus::CharacterNameTaken, 0, nullptr, entry.worldName};
        }
    }
    if (entry.players >= entry.capacity) {
        return MatchSeat{LobbyStatus::Full, 0, nullptr, entry.worldName};
    }
    uint8_t cabin_k = 0;
    if (known != entry.reservations.end()) {
        cabin_k = known->second.cabin_k;
        if (cabin_k == 0 || cabin_k > entry.capacity) {
            return MatchSeat{LobbyStatus::Invalid, 0, nullptr, entry.worldName};
        }
        for (const auto& [user, reservation]: entry.reservations) {
            if (user != username && reservation.cabin_k == cabin_k) {
                return MatchSeat{LobbyStatus::Invalid, 0, nullptr, entry.worldName};
            }
        }
    } else {
        for (const auto& [user, reservation]: entry.reservations) {
            if (reservation.character_name == effective_name) {
                return MatchSeat{LobbyStatus::CharacterNameTaken, 0, nullptr, entry.worldName};
            }
        }
        for (uint8_t k = 1; k <= entry.capacity; ++k) {
            const bool taken =
                    std::any_of(entry.reservations.begin(), entry.reservations.end(),
                                [k](const auto& pair) { return pair.second.cabin_k == k; });
            if (!taken) {
                cabin_k = k;
                break;
            }
        }
        if (cabin_k == 0) {
            return MatchSeat{LobbyStatus::Full, 0, nullptr, entry.worldName};
        }
    }
    uint8_t player_id = 1;
    while (entry.usernames.count(player_id) != 0) ++player_id;
    try {
        if (!entry.events.try_push(MatchEvent(PlayerJoined{player_id, statuses, appearance,
                                                           effective_name, username, cabin_k}),
                                   kMatchLeaveReserve)) {
            return MatchSeat{LobbyStatus::Full, 0, nullptr, entry.worldName};
        }
    } catch (const ClosedQueue&) {
        return MatchSeat{LobbyStatus::NotFound, 0, nullptr, entry.worldName};
    }
    entry.reservations[username] = PlayerReservation{effective_name, cabin_k};
    entry.usernames[player_id] = username;
    entry.characters[player_id] = effective_name;
    ++entry.players;
    return MatchSeat{LobbyStatus::Ok, player_id, &entry.events, entry.worldName, entry.capacity};
}

MatchSeat MatchesMonitor::create(const std::string& codeMatch, const std::string& worldName,
                                 const std::string& username, const std::string& characterName,
                                 const std::shared_ptr<Queue<ServerMessage>>& statuses,
                                 const CharacterAppearance& appearance) {
    if (codeMatch.empty() || !worldmodel::MapRules().isValidWorldName(worldName)) {
        return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
    }

    worldmodel::World world;
    uint8_t capacity;
    try {
        const worldmodel::WorldRepository repo(worldsDir);
        world = repo.load(worldName);
        const std::vector<worldmodel::ValidationIssue> issues =
                worldmodel::WorldValidator().validate(world);
        if (!issues.empty()) {
            return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
        }
        capacity = capacityFor(world);
        if (capacity == 0)
            return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
    } catch (const std::exception&) {
        return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
    }

    std::lock_guard<std::mutex> lock(mtx);
    if (const std::optional<LobbyStatus> error = identityError(username, characterName)) {
        return MatchSeat{*error, 0, nullptr, {}};
    }
    if (matches.count(codeMatch) > 0 || MatchPersistence(savesDir).exists(codeMatch)) {
        return MatchSeat{LobbyStatus::NameTaken, 0, nullptr, {}};
    }

    auto entry = std::make_unique<MatchEntry>(output, std::move(world), codeMatch, worldName,
                                              savesDir, false, config_);
    MatchEntry& created = *entry;
    created.worldName = worldName;
    created.capacity = capacity;
    matches.emplace(codeMatch, std::move(entry));
    created.match.start();
    return joinLocked(created, username, characterName, statuses, appearance);
}

MatchSeat MatchesMonitor::join(const std::string& codeMatch, const std::string& username,
                               const std::string& characterName,
                               const std::shared_ptr<Queue<ServerMessage>>& statuses,
                               const CharacterAppearance& appearance) {
    std::lock_guard<std::mutex> lock(mtx);
    if (const std::optional<LobbyStatus> error = identityError(username, characterName)) {
        return MatchSeat{*error, 0, nullptr, {}};
    }
    if (codeMatch.empty()) {
        return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
    }
    auto it = matches.find(codeMatch);
    bool restored = false;
    if (it == matches.end()) {
        const MatchPersistence persistence(savesDir);
        if (!persistence.exists(codeMatch)) {
            return MatchSeat{LobbyStatus::NotFound, 0, nullptr, {}};
        }
        std::string savedWorldName;
        for (const auto& summary: persistence.list_saves()) {
            if (summary.code_match == codeMatch) {
                savedWorldName = summary.world_name;
                break;
            }
        }
        if (savedWorldName.empty()) {
            return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
        }
        worldmodel::World world;
        uint8_t capacity = 0;
        std::unique_ptr<MatchEntry> entry;
        try {
            const worldmodel::WorldRepository repo(worldsDir);
            world = repo.load(savedWorldName);
            if (!worldmodel::WorldValidator().validate(world).empty()) {
                return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
            }
            capacity = capacityFor(world);
            if (capacity == 0) {
                return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
            }
            entry = std::make_unique<MatchEntry>(output, std::move(world), codeMatch,
                                                 savedWorldName, savesDir, true, config_);
        } catch (const std::exception&) {
            return MatchSeat{LobbyStatus::Invalid, 0, nullptr, {}};
        }
        entry->worldName = savedWorldName;
        entry->capacity = capacity;
        it = matches.emplace(codeMatch, std::move(entry)).first;
        it->second->match.start();
        restored = true;
    }
    MatchSeat seat = joinLocked(*it->second, username, characterName, statuses, appearance);
    seat.worldName = it->second->worldName;
    if (restored && seat.status != LobbyStatus::Ok) {
        it->second->events.close();
        it->second->match.join();
        matches.erase(it);
    }
    return seat;
}

uint8_t MatchesMonitor::capacityFor(const worldmodel::World& world) const {
    unsigned cabins = 0;
    const auto farm = world.maps.find("farm");
    if (farm != world.maps.end()) {
        for (const auto& object: farm->second.objects) {
            if (object.role == worldmodel::ObjectRole::Cabin)
                ++cabins;
        }
    }
    return static_cast<uint8_t>(std::min(cabins, static_cast<unsigned>(config_.max_players)));
}

std::vector<WorldSummary> MatchesMonitor::validWorldSummaries() const {
    const worldmodel::WorldRepository repository(worldsDir);
    const worldmodel::WorldValidator validator;
    const worldmodel::MapRules rules;
    std::vector<WorldSummary> result;
    for (const std::string& name: repository.listWorlds()) {
        if (!rules.isValidWorldName(name))
            continue;
        try {
            const worldmodel::World world = repository.load(name);
            const uint8_t capacity = capacityFor(world);
            if (capacity > 0 && validator.validate(world).empty()) {
                result.push_back({world.name, "", capacity});
            }
        } catch (const worldmodel::FormatError&) {
            // Los mundos corruptos no se ofrecen en el lobby.
        }
    }
    return result;
}

std::vector<std::string> MatchesMonitor::validWorldNames() const {
    std::vector<std::string> result;
    for (const auto& world: validWorldSummaries()) result.push_back(world.name);
    return result;
}

void MatchesMonitor::leave(const std::string& codeMatch, uint8_t player_id) {
    std::lock_guard<std::mutex> lock(mtx);
    const auto it = matches.find(codeMatch);
    if (it == matches.end()) {
        return;
    }

    MatchEntry& entry = *it->second;
    if (entry.usernames.erase(player_id) == 0)
        return;
    entry.characters.erase(player_id);
    try {
        entry.events.push(MatchEvent(PlayerLeft{player_id}));
    } catch (const ClosedQueue&) {
        // El match ya terminó: sus colas de salida ya están cerradas.
    }
    --entry.players;
    if (entry.players > 0) {
        return;
    }

    entry.events.close();
    entry.match.join();
    matches.erase(it);
}

void MatchesMonitor::closeAll() {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& [name, entry]: matches) {
        entry->events.close();
        entry->match.join();
    }
    matches.clear();
}

std::vector<SavedMatchSummary> MatchesMonitor::savedMatches() const {
    return MatchPersistence(savesDir).list_saves();
}

std::vector<SaveSummary> MatchesMonitor::savedMatchesFor(const std::string& username) {
    const std::lock_guard<std::mutex> lock(mtx);
    auto saves = MatchPersistence(savesDir).list_for(username);
    const auto worlds = validWorldSummaries();
    for (auto& save: saves) {
        for (const auto& world: worlds) {
            if (world.name == save.worldName)
                save.maxPlayers = world.maxPlayers;
        }
        save.multiplayer = save.maxPlayers > 1;
        const auto active = matches.find(save.codeMatch);
        if (active != matches.end())
            save.connectedPlayers = active->second->players;
    }
    return saves;
}
