#ifndef COMMON_COMMAND_H
#define COMMON_COMMAND_H

#include <cstdint>
#include <string>
#include <variant>

#include "common_constants.h"

// Cliente -> servidor: solicitudes del jugador, sujetas a validación del dominio.
// La conexión identifica al jugador; los structs describen únicamente el pedido.
namespace protocol {

// Código de cada comando en la red; lo usan el sender y el receiver.
enum class ClientMessageType : uint8_t {
    Move = 1,
    Pick = 2,
    Take = 3,
    Sleep = 4,
    Wake = 5,
    Chat = 6,
    GiftResponse = 7,
    ToggleWalking = 8,
    SelectSlot = 9,
    Discard = 10,
    OpenContainer = 11,
    CloseContainer = 12,
    ContainerTransfer = 13,
    PlaceFurniture = 14,
    GrabFurniture = 15,
    DonateCommunity = 16
};

// Move: camina en la dirección dada (y la fija como facing).
struct MoveMessage {
    Direction direction;
};

// Pick: usa la herramienta del casillero `slot` sobre la celda enfrentada.
// Incluye el slot para sincronizar la herramienta al ejecutar esta acción,
// aunque ya se haya enviado un SelectSlotMessage.
struct PickMessage {
    Direction direction;
    uint8_t slot;
};

// Take: solicita interactuar con las manos en la celda propia o su entorno
// (recoger objetos, cosechar, ordeñar u ofrecer un regalo, según el objetivo).
// direction actualiza hacia dónde mira el jugador; slot identifica lo equipado.
// El servidor determina el objetivo y valida el alcance y el inventario.
struct TakeMessage {
    Direction direction;
    uint8_t slot;
};

// Sleep: responde al aviso de la cama. accept = true confirma dormir (y
// avanzar de día si ya aceptaron todos); false cancela: sale de la cama y
// recupera el movimiento.
struct SleepMessage {
    bool accept;
};

// Wake: apretó OK en el popup del nuevo día. El día arranca cuando todos lo mandaron.
struct WakeMessage {};

// Chat: texto libre del jugador. Puede ser mensaje público, privado (@nombre) o
// un comando que empieza con '/'. El parseo y el routing los hace el server.
struct ChatMessage {
    std::string text;
};

// GiftResponse: respuesta a un regalo de item de otro jugador. accept = true
// confirma recibirlo (y lo suma al inventario); false cancela: no lo recibe.
struct GiftResponseMessage {
    uint8_t sender_id;
    bool accept;
};

// ToggleWalking: alterna el modo de caminar de 2 a 1 celda por movimiento.
// El servidor puede ignorar el estado manual si el jugador está gravemente herido.
struct ToggleWalkingMessage {};

// Selección del hotbar, incluso cuando todavía no se usa el objeto.
struct SelectSlotMessage {
    uint8_t slot;
};

// Solicita eliminar amount unidades del slot del inventario mediante el tacho.
// El servidor valida cantidad y objeto; las herramientas no se pueden descartar.
struct DiscardMessage {
    uint8_t slot;
    uint8_t amount;
};
// Solicita abrir el cofre de (x, y) en la escena actual del jugador.
// El servidor verifica alcance y disponibilidad; solo un jugador puede abrirlo.
struct OpenContainerMessage {
    uint16_t x;
    uint16_t y;
};
// Solicita cerrar el cofre que tiene abierto el jugador y liberar su uso.
// No lleva coordenadas: el servidor conserva cuál es su contenedor abierto.
struct CloseContainerMessage {};
// Destino de la transferencia: al inventario del jugador o al del cofre.
enum class ContainerDirection : uint8_t { ToInventory = 0, ToContainer = 1 };
// Solicita transferir objetos entre el inventario y el cofre abierto de (x, y).
// direction define el destino y slot pertenece al inventario de origen.
// La implementación actual admite amount = 1; el servidor valida espacio y sesión.
struct ContainerTransferMessage {
    uint16_t x;
    uint16_t y;
    ContainerDirection direction;
    uint8_t slot;
    uint8_t amount;
};
// Solicita colocar el mueble del slot en (x, y), en la escena actual.
// facing: 0 frente, 1 derecha, 2 atrás, 3 izquierda. El servidor valida la
// orientación admitida, la huella y el alcance antes de consumir el objeto.
struct PlaceFurnitureMessage {
    uint16_t x;
    uint16_t y;
    uint8_t slot;
    uint8_t facing;
};
// Solicita recoger el mueble cuya huella contiene (x, y), en la escena actual.
// El servidor verifica las condiciones de recogida y el espacio del inventario.
struct GrabFurnitureMessage {
    uint16_t x;
    uint16_t y;
};

// Solicita aportar al lote comunitario identificado por set_id.
// El servidor determina qué requisitos faltan y qué objetos o dinero consumir;
// admite aportes parciales y valida el alcance del tablero.
struct DonateCommunityMessage {
    uint8_t set_id;
};

// Comando recibido o encolado en memoria; contiene exactamente una variante.
using ClientMessage =
        std::variant<MoveMessage, PickMessage, TakeMessage, SleepMessage, WakeMessage, ChatMessage,
                     GiftResponseMessage, ToggleWalkingMessage, SelectSlotMessage, DiscardMessage,
                     OpenContainerMessage, CloseContainerMessage, ContainerTransferMessage,
                     PlaceFurnitureMessage, GrabFurnitureMessage, DonateCommunityMessage>;

}  // namespace protocol

#endif
