#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/common_command.h"
#include "common/common_server_status.h"
#include "game/LocalWorldView.h"

namespace game {

// Un jugador tal como lo describe el servidor (los demás y yo).
struct RemotePlayer {
    int cellX = 0;
    int cellY = 0;
    world::Direction facing = world::Direction::Front;
    bool moving = false;
    int toolUseRemaining = 0;
    // Herramienta del último golpe (la manda el servidor en ServerToolUsed).
    std::optional<world::ItemKind> activeTool;
    CharacterAppearance appearance;
    std::optional<std::string> carriedContent;
    int health = 0;
    int maxHealth = 0;
    int energy = 0;        // x100
    int maxEnergy = 0;     // x100
    bool fainted = false;  // desmayado por falta de energía
    // Reacción al daño: la enciende el flanco de health en ServerStatus
    // (bajó = titilación con ventana; 0 = desmayo, se queda tirado hasta
    // que la vida vuelva a subir). Mismo dato y misma regla que
    // World::damage_player en el server.
    world::ActionKind reaction = world::ActionKind::Idle;
    int reactionRemaining = 0;
};

// Enemigo del server: la vista lo sigue por id; la acción dura su ventana.
struct RemoteEnemy {
    ViewEntity entity;
    // Última acción recibida: detecta el flanco que enciende la ventana.
    EnemyAction lastReceived = EnemyAction::Idle;
    // Ticks que faltan para que el golpe o el daño vuelvan a quieto.
    int actionRemaining = 0;
};

// Todo lo que el cliente sabe del mundo por lo que mandó el servidor,
// antes de armar la vista. Solo datos: lo escribe ServerStateMirror y lo
// lee ViewAssembler.
struct RemoteWorld {
    uint8_t localPlayerId = 0;
    // Nombres públicos recibidos del servidor, conservados entre mapas.
    std::map<uint8_t, std::string> names;
    std::vector<ServerMapPlayer> worldMapPlayers;
    std::map<uint8_t, RemotePlayer> players;
    // IDs de los jugadores en la cama (último aviso de ServerSleepingPlayers).
    std::vector<uint8_t> sleepers;
    std::map<uint8_t, ViewEntity> animals;
    std::map<uint16_t, RemoteEnemy> enemies;
    // Proyectiles (llamas del skull): sin ventana de acción, solo la celda.
    std::map<uint16_t, ViewEntity> projectiles;
    std::map<std::pair<int, int>, ViewResource> resources;
    // Lista (no mapa por celda): varios huevos pueden estar apilados.
    std::vector<ViewDroppedItem> dropped;
    std::vector<ViewCrop> crops;
    std::vector<ViewFurniture> furniture;
    std::vector<ViewGroundEffect> groundEffects;
    std::map<int, ViewInventorySlot> inventory;
    // Eventos llegados desde el último update(); el ensamblado los pasa a la vista.
    std::vector<ViewObtained> obtained;
    std::optional<ViewGiftRequest> giftRequest;
};

}  // namespace game
