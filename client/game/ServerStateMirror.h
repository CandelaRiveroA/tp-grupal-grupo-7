#pragma once

#include <cstdint>
#include <vector>

#include "common/common_server_status.h"
#include "game/InteractionStarter.h"
#include "game/LocalWorldView.h"
#include "game/RemoteWorld.h"
#include "game/WireTranslator.h"
#include "world/CharacterCatalog.h"

namespace game {

// Refleja en RemoteWorld (y en los eventos de la vista) lo que manda el
// servidor. El lote Reset…SyncEnd se acumula y se aplica de una al llegar
// el cierre: si se aplicara de a mensajes, un frame entre el Reset y las
// entidades dibujaría el mundo vacío (el parpadeo). Cada mensaje tiene su
// handler (sobrecarga); los que no importan al cliente se ignoran.
class ServerStateMirror {
public:
    ServerStateMirror(RemoteWorld& world, LocalWorldView& view, const WireTranslator& wire,
                      InteractionStarter& interactions, const world::CharacterCatalog& characters,
                      int toolUseDurationTicks);

    void apply(const ServerMessage& message);

    // ¿Se descartó un lote por superar el tope? Quien es dueño de la
    // conexión la corta.
    bool overflowed() const;

private:
    // Eventos que se aplican ya, fuera del lote. Devuelve si lo era.
    bool applyImmediate(const ServerMessage& message);

    // Aplica un mensaje al estado ya (sin pasar por el buffer de lote).
    void applyNow(const ServerMessage& message);

    // El lote es el estado completo: enemigos, jugadores y proyectiles que
    // no volvieron en él ya no existen en el server.
    void pruneToBatch();

    void flushBatch();

    // ¿El mensaje es de otro jugador? (ni del local ni de sistema)
    bool isIncomingChat(const ServerChat& chat) const;

    // Eventos inmediatos: devuelven true.
    bool immediate(const ServerSessionInfo& info);
    bool immediate(const ServerChat& chat);
    bool immediate(const ServerSetCompleted& set);
    bool immediate(const ServerVictory& victory);
    template <typename Other>
    bool immediate(const Other& /*other*/) {
        return false;
    }

    void handle(const ServerWorldPlayers& players);
    void handle(const ServerContainerState& container);
    void handle(const ServerPlayerName& name);
    void handle(const ServerInventoryFull& full);
    void handle(const ServerPlayerHeld& held);
    void handle(const ServerGiftAccepted& accepted);
    void handle(const ServerReset& reset);
    void handle(const ServerCommunityProgress& progress);
    void handle(const ServerGold& gold);
    void handle(const ServerNpcPlacement& placement);
    void handle(const ServerMapChange& mapChange);
    void handle(const ServerMarketOffer& offer);
    void handle(const ServerCrop& crop);
    void handle(const ServerGroundEffect& ground);
    void handle(const ServerAnimal& animal);
    void handle(const ServerEnemy& enemy);
    void handle(const ServerProjectile& projectile);
    void handle(const ServerLeave& leave);
    void handle(const ServerStatus& status);
    void handle(const ServerSleep& sleep);
    void handle(const ServerDayEnd& dayEnd);
    void handle(const ServerDay& day);
    void handle(const ServerSleepingPlayers& sleepers);
    void handle(const ServerClock& clock);
    void handle(const ServerResourceHit& hit);
    void handle(const ServerResource& resource);
    void handle(const ServerFurniture& furniture);
    void handle(const ServerDropped& dropped);
    void handle(const ServerInventorySlot& slot);
    void handle(const ServerObtained& obtained);
    void handle(const ServerGiftRequest& gift);
    void handle(const ServerGiftAnswered& answered);
    void handle(const ServerToolUsed& used);
    template <typename Other>
    void handle(const Other& /*other*/) {}

    RemoteWorld& world_;
    LocalWorldView& view_;
    const WireTranslator& wire_;
    InteractionStarter& interactions_;
    const world::CharacterCatalog& characters_;
    int toolUseDurationTicks_;
    bool pendingDayChanged_ = false;
    bool overflowed_ = false;
    // Lote Reset…SyncEnd en curso. Vacío = sin lote.
    std::vector<ServerMessage> batch_;
};

}  // namespace game
