#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <cstdint>
#include <map>
#include <string>

#include "domain/inventory/item_types.h"

struct DayConfig {
    // Duración real de un día de juego. El reloj recorre kDayClockMinutes
    // (1200 minutos de juego) durante este tiempo.
    uint32_t duration_seconds = 840;
};

struct PlayerConfig {
    uint16_t health = 100;
    uint16_t energy = 10000;
    uint8_t sword_damage = 5;
    uint8_t wounded_sword_damage = 3;
};

struct EnemyStats {
    uint8_t health = 0;
    uint8_t damage = 0;
};

struct SkullStats {
    uint8_t health = 50;
    uint8_t damage = 5;
    uint8_t green_flame_damage = 10;
};

struct EnemiesConfig {
    EnemyStats skeleton{15, 5};
    EnemyStats orc{10, 7};
    EnemyStats vampire{25, 10};
    EnemyStats vampiress{20, 5};
    SkullStats skull;
};

struct AnimalConfig {
    uint16_t buy_price = 0;
    uint16_t sell_price = 0;
    uint16_t limit = 0;
};

struct PriceConfig {
    uint16_t buy = 0;
    uint16_t sell = 0;
};

struct GameConfig {
    DayConfig day;
    uint16_t max_players = 4;
    PlayerConfig player;
    EnemiesConfig enemies;
    AnimalConfig cow{80, 40, 5};
    AnimalConfig chicken{20, 10, 10};
    std::map<ItemID, PriceConfig> prices;
    std::map<std::string, uint16_t> furniture;

    GameConfig();

    // Instancia inmutable con los valores por defecto. Se usa como argumento
    // por defecto para no romper los constructores existentes.
    static const GameConfig& defaults();

    // Si el archivo no existe, está incompleto o es inválido, devuelve una
    // configuración con los valores por defecto.
    static GameConfig load(const std::string& path);

    uint16_t buy_price(ItemID id) const;
    uint16_t sell_price(ItemID id) const;
    uint16_t furniture_price(const std::string& content_id, uint16_t fallback) const;
};

// Configuración del servidor cargada una sola vez. Usa TALLER_SERVER_CONFIG
// si está definida; si no, config.toml del directorio actual.
const GameConfig& server_config();

#endif  // GAME_CONFIG_H
