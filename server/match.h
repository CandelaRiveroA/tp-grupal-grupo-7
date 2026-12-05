#ifndef MATCH_H
#define MATCH_H

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <variant>
#include <vector>

#include "commands/chat_command.h"
#include "common/model/draft/CharacterAppearance.h"
#include "domain/map/world.h"
#include "world_model/World.h"

#include "common_command.h"
#include "common_queue.h"
#include "common_server_status.h"
#include "common_worker.h"
#include "game_config.h"
#include "match_persistence.h"
#include "server_output_monitor.h"
#include "world_view.h"

#define kMatchEventCapacity 256
#define kMatchLeaveReserve 4

struct PlayerReservation {
    std::string character_name;
    uint8_t cabin_k;
};

struct PlayerMessage {
    uint8_t player_id;
    protocol::ClientMessage message;
};

struct PlayerJoined {
    uint8_t player_id;
    std::shared_ptr<Queue<ServerMessage>> statuses;
    // Personalizacion del personaje que mando al entrar (MatchRequest).
    CharacterAppearance appearance;
    // Nombre del personaje (único por partida): el que se muestra en el chat
    // y contra el que se resuelve el '@' de los mensajes privados.
    std::string characterName;
    std::string username = {};
    uint8_t cabin_k = 0;  // Asignado por el monitor.
};

struct PlayerLeft {
    uint8_t player_id;
};

// Cambio de salto de la hora de juego. `generation` identifica el día que lo
// produjo: un reinicio del día (sueño, salida) deja pasos viejos en la cola
// y Match los descarta.
struct ClockStep {
    uint16_t minutes;
    uint32_t generation;
};

// Dispara el paso de movimiento de animales y enemigos (un paso por segundo).
struct CreatureTick {};

// Dispara la persecución de enemigos y el vuelo de las llamas. Va 10 veces
// más seguido que CreatureTick: es el mismo ritmo que el jugador (400 ms).
struct EnemyTick {};

using MatchEvent =
        std::variant<PlayerJoined, PlayerMessage, PlayerLeft, CreatureTick, EnemyTick, ClockStep>;

// Publica ClockStep con generación; Match termina el día al llegar al límite.
// restart() invalida los pasos anteriores y reinicia desde la hora indicada.
class DayClock: public Worker {
private:
    Queue<MatchEvent>& events;
    std::atomic<bool> restart_requested;
    std::atomic<uint32_t> day_generation;
    std::atomic<uint16_t> start_minutes_;
    uint32_t day_duration_seconds;

public:
    explicit DayClock(Queue<MatchEvent>& events, const GameConfig& config = GameConfig::defaults());

    void restart(uint16_t start_minutes = 0);
    uint32_t generation() const;

protected:
    void execute() override;
};

class Match: public Worker {
private:
    Queue<MatchEvent>& events;
    ServerOutputMonitor& output;
    const GameConfig* config_;
    World world;
    std::set<uint8_t> free_cabins_;
    std::map<uint8_t, uint8_t> player_cabin_;
    DayClock clock;
    std::map<uint8_t, std::shared_ptr<Queue<ServerMessage>>> outputs;
    // Nombre de personaje por jugador (para mostrar en el chat y resolver '@').
    std::map<uint8_t, std::string> character_names;
    ChatRouter chat_router;
    WorldView views;
    // Último ServerSleep enviado: solo se manda si cambió.
    uint8_t sleeping_sent;
    uint8_t total_sent;
    std::vector<uint8_t> sleepers_sent;
    // Última hora de juego enviada (minutos desde las 6:00).
    uint16_t clock_minutes_sent;

    void handle(const PlayerJoined& joined);
    void handle(const PlayerMessage& event);
    void handle_chat(uint8_t player_id, const std::string& text);
    void handle(const PlayerLeft& left);
    void finish_day();
    void handle(const CreatureTick& tick);
    void handle(const EnemyTick& tick);
    void handle(const ClockStep& step);
    void sync_all();
    void place_minerals();
    void place_enemies();
    void broadcast(const ServerMessage& message);
    void send_to(uint8_t player_id, const ServerMessage& message);
    void push_sleep_state();
    void broadcast_clock(uint16_t minutes);
    void sync_day();
    void closeOutputs();
    void flush_community_events();

    // Para persistencia
    std::string code_match_;
    std::string world_name_;
    MatchPersistence persistence_;
    std::map<uint8_t, std::string> usernames_;
    std::map<std::string, SavedPlayerData> saved_players_;

    void save_match();

public:
    Match(Queue<MatchEvent>& events, ServerOutputMonitor& output, worldmodel::World&& world_model,
          std::string code_match = {}, std::string world_name = {}, std::string saves_dir = "saves",
          bool load_from_save = false, const GameConfig& config = GameConfig::defaults());
    // Solo antes de start(): el monitor copia las reservas del guardado.
    std::map<std::string, PlayerReservation> reserved_players() const;

protected:
    void execute() override;
};

#endif
