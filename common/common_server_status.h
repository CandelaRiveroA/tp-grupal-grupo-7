#ifndef COMMON_SERVER_STATUS_H
#define COMMON_SERVER_STATUS_H

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "common/model/draft/CharacterAppearance.h"

#include "common_constants.h"

// Servidor -> cliente: estados confirmados, respuestas y eventos de la partida.
// Estos códigos identifican el payload que serializan el sender y el receiver.
enum class ServerMessageType : uint8_t {
    Status = 1,
    Welcome = 2,
    Leave = 3,
    Resource = 4,
    Dropped = 5,
    InventorySlot = 6,
    Obtained = 7,
    ToolUsed = 8,
    ResourceHit = 9,
    Reset = 10,
    Animal = 11,
    Sleep = 12,
    Furniture = 13,
    Day = 14,
    SleepingPlayers = 15,
    Clock = 16,
    DayEnd = 17,
    SyncEnd = 18,
    Crop = 19,
    GroundEffect = 20,
    Enemy = 21,
    Projectile = 22,
    Chat = 23,
    GiftRequest = 24,
    GiftAnswered = 25,
    SetCompleted = 26,
    Victory = 27,
    Gold = 28,
    NpcPlacement = 29,
    MarketOffer = 30,
    MapChange = 31,
    PlayerHeld = 32,
    GiftAccepted = 33,
    PlayerName = 34,
    InventoryFull = 35,
    WorldPlayers = 36,
    ContainerState = 37,
    CommunityProgress = 38,
    SessionInfo = 39,
};

// Estado de daño visible de un recurso picable.
enum class ResourceDamage : uint8_t { Intact = 0, Cracked = 1, Broken = 2 };

// Consecuencia visible en el suelo de una celda (tierra arada / regada /
// charco de sangre).
enum class GroundEffect : uint8_t { Dug = 0, Watered = 1, Blood = 2 };

// Estado visible de un jugador: posición, dirección, apariencia y estadísticas.
// Forma parte del snapshot de su escena; player_id indica a quién corresponde.
struct ServerStatus {
    uint8_t player_id;
    uint16_t x;
    uint16_t y;
    Direction direction;
    // Personalizacion del personaje: indices de capa sin validar. El server
    // no conoce los counts de characters.toml, asi que el cliente los acota
    // al dibujar y cae al 0 (default) si estan fuera de rango. Viaja en cada
    // lote para que un joiner tarde la reciba de todos los jugadores.
    CharacterAppearance appearance;
    // Vida y energia del jugador (energia escalada x100).
    uint16_t health;
    uint16_t max_health;
    uint16_t energy;      // x100
    uint16_t max_energy;  // x100
    // 1 = desmayado por energía o por fin de horario. 0 = no.
    uint8_t fainted;
    ServerStatus(uint8_t player_id, uint16_t x, uint16_t y, Direction direction,
                 const CharacterAppearance& appearance, uint16_t health, uint16_t max_health,
                 uint16_t energy, uint16_t max_energy, uint8_t fainted):
            player_id(player_id),
            x(x),
            y(y),
            direction(direction),
            appearance(appearance),
            health(health),
            max_health(max_health),
            energy(energy),
            max_energy(max_energy),
            fainted(fainted) {}
};

// Datos de la sesión para la interfaz de ajustes: capacidad máxima del mundo
// y código de unión. join_code se envía vacío en partidas individuales.
struct ServerSessionInfo {
    uint8_t capacity;
    std::string join_code;
};

// Bienvenida posterior a una entrada aceptada por el lobby.
// Asigna el ID de esta conexión e indica el mundo base que debe cargar el cliente.
struct ServerWelcome {
    uint8_t player_id;
    std::string worldName;
    ServerWelcome(uint8_t player_id, const std::string& worldName = {}):
            player_id(player_id), worldName(worldName) {}
};

// Notifica que un jugador dejó la partida; el cliente retira su representación
// y su nombre público utilizando player_id.
struct ServerLeave {
    uint8_t player_id;
};

// Estado visible de un recurso del mapa (piedra, árbol u otro contenido).
// (x, y) pertenece a la escena actual; content_id elige el visual y damage su daño.
struct ServerResource {
    uint16_t x;
    uint16_t y;
    std::string content_id;
    ResourceDamage damage;
};

// true = se levanta con Take y anima (huevo); false = solo suma al inventario.
struct ServerDropped {
    uint16_t x;
    uint16_t y;
    std::string content_id;
    bool interactive;
};

// count 0 = slot vacío (content_id vacío, tradable y quality indiferentes).
// tradable: lo decide el servidor (Item::can_be_traded): las herramientas
// no se regalan y el cliente ni ofrece el intercambio. Es la fuente única
// de esa regla, así no se duplica el vocabulario en el cliente.
// quality: 1..5 = BASE..PERFECT (el mismo orden que ServerCrop y que
// Quality del servidor). Vale 1 (BASE) para herramientas y cualquier ítem
// sin calidad propia.
struct ServerInventorySlot {
    uint8_t slot;
    uint8_t count;
    std::string content_id;
    bool tradable;
    // quality: 1..5 = BASE..PERFECT (el mismo orden que ServerCrop y que
    // Quality del servidor). Vale 1 (BASE) para herramientas y cualquier
    // ítem sin calidad propia.
    uint8_t quality = 1;
    // 0,0 = no colocable; la huella del cofre es 1x1, independiente del sprite.
    uint8_t footprint_columns = 0;
    uint8_t footprint_rows = 0;
    uint8_t side_footprint_columns = 0;
    uint8_t side_footprint_rows = 0;
};

// El jugador local obtuvo un contenido (evento puntual, no estado).
struct ServerObtained {
    std::string content_id;
};

// El jugador player_id usó una herramienta (animación de golpe). content_id es
// el contenido equipado (vacío = manos); el cliente elige la animación por él.
struct ServerToolUsed {
    uint8_t player_id;
    std::string content_id;
};

// Impacto confirmado: no depende de cambios del estado visual.
struct ServerResourceHit {
    uint16_t x;
    uint16_t y;
    bool destroyed;
};

// Inicia un lote de estado completo. Al aplicarlo, el cliente reemplaza el
// estado anterior: los objetos y slots que no vuelvan a describirse desaparecen.
// La aplicación se completa al recibir ServerSyncEnd para evitar estados a medias.
struct ServerReset {};

// Último mensaje de cada lote de estado: sin él el cliente no sabe dónde
// termina el lote y puede dibujar un frame entre el Reset y las entidades
// (mundo vacío = el parpadeo). El cliente aplica el lote recién acá.
struct ServerSyncEnd {};

// Animal del mundo (vaca, gallina). kind es el vocabulario de characters.toml;
// ready_to_milk avisa al jugador que la vaca se puede ordeñar; direction es hacia dónde mira.
struct ServerAnimal {
    uint8_t id;
    std::string kind;
    uint16_t x;
    uint16_t y;
    Direction direction;
    bool ready_to_milk;
};

// Enemigo del mundo (esqueleto, orco, vampiro, skull). kind es el vocabulario de
// enemies.toml; health 0 = muerto (el cliente muestra la pose de muerte).
struct ServerEnemy {
    uint16_t id;
    std::string kind;
    uint16_t x;
    uint16_t y;
    Direction direction;
    uint8_t health;
    EnemyAction action;
};

// Llama de un skull: viaja en línea recta por celdas. kind es el vocabulario de
// enemies.toml (skull_fire, skull_fire_green); no lleva vida ni acción.
struct ServerProjectile {
    uint16_t id;
    std::string kind;
    uint16_t x;
    uint16_t y;
    Direction direction;
};

// Aviso de sueño: sleeping de total jugadores están en la cama. Mientras
// sleeping > 0 el aviso queda abierto; en 0 se cierra (nadie duerme más).
struct ServerSleep {
    uint8_t sleeping;
    uint8_t total;
};

// Se terminó el día (sueño o timeout): la pantalla queda en negro hasta que
// todos manden WakeMessage. Sin payload.
struct ServerDayEnd {};

// Amaneció: todos despertaron y arranca el día nuevo. Sin payload.
struct ServerDay {};

// Quiénes están en la cama (sus IDs). Va a todos: el aviso ServerSleep solo
// le dice al durmiente cuántos son, no quién duerme.
struct ServerSleepingPlayers {
    std::vector<uint8_t> players;
};

// Día y hora de juego: día de 1 a 28, y minutos desde las 6:00 (0 a 1200,
// las 2:00 del día siguiente). La hora cambia de a 10 minutos de juego.
struct ServerClock {
    uint8_t day;
    uint16_t minutes;
};

// Mueble colocado en el mundo (cama, mesa, silla). Va aparte de
// ServerDropped para que el cliente no lo trate como un ítem del piso.
struct ServerFurniture {
    uint16_t x;
    uint16_t y;
    std::string content_id;
    uint8_t facing = 0;
    bool interactive = false;
    bool open = false;
    uint8_t footprint_columns = 1;
    uint8_t footprint_rows = 1;
    uint8_t side_footprint_columns = 0;
    uint8_t side_footprint_rows = 0;
};

// Cultivo plantado. crop_id es el contentId del producto (ej. "strawberry").
// stage: 0 semilla, 1..5 crecimiento, 6 cosecha. quality: 1..5 = BASE..PERFECT,
// el mismo orden que qualities de crops.toml (solo importa en la cosecha).
struct ServerCrop {
    uint16_t x;
    uint16_t y;
    std::string crop_id;
    uint8_t stage;
    bool needs_water;
    bool interactive;
    uint8_t quality;
};

// Consecuencia en una celda: tierra arada/regada, o charco de sangre
// (Blood, estado PERSISTENTE del dia: se seca al terminar el dia o lo
// consume una vampira). Se incluye en el estado de la escena del cliente.
// Una celda regada manda Dug y después Watered.
struct ServerGroundEffect {
    uint16_t x;
    uint16_t y;
    GroundEffect effect;
};

// Mensaje de chat: player_id y characterName identifican al emisor (0/vacío si
// es un mensaje de sistema, ej. respuesta de un cheat o error). system = true
// indica que el cliente debe mostrarlo sin prefijo de jugador ("Servidor: ...").
struct ServerChat {
    uint8_t player_id;
    std::string characterName;
    std::string text;
    bool system;
};

// Pedido de regalo hacia el receptor: el emisor ofreció su ítem equipado
// (content_id) y el server lo reenvía junto con su characterName (el mismo
// que ServerChat) para el copy del popup del receptor.
struct ServerGiftRequest {
    uint8_t sender_id;
    std::string characterName;
    std::string content_id;
};

// El receptor contestó el pedido de regalo (aceptando o rechazando): el
// server lo manda SOLO al emisor, que así cierra su popup de espera.
// Evento sin payload, igual que ServerDayEnd.
struct ServerGiftAnswered {};

// Objetivo individual dentro de un lote comunitario; no se envía por separado.
// goal_id identifica el requisito, current su progreso y total la meta requerida.
// completed indica si ese requisito ya está satisfecho.
struct ServerCommunityGoal {
    std::string goal_id;
    uint16_t current;
    uint16_t total;
    bool completed;
};

// Progreso completo del lote comunitario set_id, compartido por la partida.
// completed indica si el lote está terminado y goals detalla sus requisitos.
// Forma parte del snapshot Reset...SyncEnd.
struct ServerCommunityProgress {
    uint8_t set_id;
    bool completed;
    std::vector<ServerCommunityGoal> goals;
};

// Evento puntual: se acaba de completar el lote comunitario set_id.
// Permite mostrar su aviso; el progreso detallado viaja en ServerCommunityProgress.
struct ServerSetCompleted {
    uint8_t set_id;
};

// Evento puntual: se completó el Centro Comunitario y debe mostrarse la victoria.
// No lleva payload.
struct ServerVictory {};

// Saldo actual de dinero del jugador destinatario; reemplaza el mostrado.
// Es un valor absoluto, no una cantidad que deba sumarse.
struct ServerGold {
    uint16_t gold;
};

// Posición física de los pies del mercader.
struct ServerNpcPlacement {
    std::string id;
    uint16_t x;
    uint16_t y;
};

// Id del mapa actual del jugador: el cliente cambia de escena por él.
struct ServerMapChange {
    std::string mapId;
};

// Compra o venta desde la perspectiva del mercader, no del jugador.
enum class ServerMarketSide : uint8_t { Sells = 0, Buys = 1 };

// Entrada del catálogo de un mercader; va dentro de ServerMarketOffer.
// content_id identifica el objeto y label su texto visible. side se interpreta
// desde el mercader: Sells vende al jugador y Buys le compra.
// Si has_price es false, price no representa un precio disponible.
struct ServerMarketEntry {
    std::string content_id;
    std::string label;
    ServerMarketSide side;
    bool has_price;
    uint16_t price;
    // 0 = sin variante; 1..5 = BASE..PERFECT (alineado con Quality del servidor).
    uint8_t quality = 0;
};

// Catálogo que ofrece merchant_id al jugador que lo consultó.
// Incluye las entradas de compra/venta y sus precios para armar el popup de mercado.
struct ServerMarketOffer {
    std::string merchant_id;
    std::vector<ServerMarketEntry> entries;
};

// Estado público del objeto seleccionado; content_id vacío = manos libres.
struct ServerPlayerHeld {
    uint8_t player_id;
    std::string content_id;
};

// Evento emitido solo después de transferir el regalo correctamente.
struct ServerGiftAccepted {
    uint8_t receiver_id;
};

// Asocia un player_id con su nombre público de personaje.
// El cliente conserva esa asociación para etiquetas y mensajes de la partida.
struct ServerPlayerName {
    uint8_t player_id;
    std::string characterName;
};

// Aviso puntual: no hay espacio en el inventario del jugador destinatario
// para una entrega solicitada. Dispara la notificación correspondiente, sin payload.
struct ServerInventoryFull {};

// Jugador ubicado en el mapa global; es un elemento de ServerWorldPlayers.
// map_id identifica la escena a la que pertenecen (x, y); appearance permite
// dibujar su marcador incluso si está en otra escena que el jugador local.
struct ServerMapPlayer {
    uint8_t player_id;
    std::string map_id;
    uint16_t x;
    uint16_t y;
    CharacterAppearance appearance;
};
// Lista completa de jugadores presentes en el mundo, incluidas otras escenas.
// Reemplaza los marcadores usados por el mapa global y sus etiquetas.
struct ServerWorldPlayers {
    std::vector<ServerMapPlayer> players;
};
// Estado privado del cofre abierto por el jugador destinatario.
// Si open es false, se cierra la interfaz y los demás campos se ignoran.
// Si open es true, (x, y) identifica el cofre de su escena e inventory_slots
// describe todo el contenido: los slots omitidos se consideran vacíos.
struct ServerContainerState {
    bool open = false;
    uint16_t x = 0;
    uint16_t y = 0;
    std::vector<ServerInventorySlot> inventory_slots;
};

// Mensaje del servidor recibido o encolado en memoria: estado, respuesta o evento.
using ServerMessage =
        std::variant<ServerStatus, ServerLeave, ServerResource, ServerDropped, ServerInventorySlot,
                     ServerObtained, ServerToolUsed, ServerResourceHit, ServerReset, ServerAnimal,
                     ServerSleep, ServerFurniture, ServerDayEnd, ServerDay, ServerSleepingPlayers,
                     ServerClock, ServerSyncEnd, ServerCrop, ServerGroundEffect, ServerEnemy,
                     ServerProjectile, ServerChat, ServerGiftRequest, ServerGiftAnswered,
                     ServerSetCompleted, ServerVictory, ServerCommunityProgress, ServerSessionInfo,
                     ServerGold, ServerNpcPlacement, ServerMarketOffer, ServerMapChange,
                     ServerPlayerHeld, ServerGiftAccepted, ServerPlayerName, ServerInventoryFull,
                     ServerWorldPlayers, ServerContainerState>;

#endif
