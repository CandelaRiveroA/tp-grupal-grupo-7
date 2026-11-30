#pragma once

#include <map>
#include <string>

#include "common/common_command.h"
#include "game/GameClient.h"
#include "game/LocalWorldView.h"
#include "game/PropAnimator.h"
#include "sdl/audio/AudioCatalog.h"
#include "world/NpcCatalog.h"

namespace core {

class SessionAudio;

// Los objetos animados del mundo (el cofre): abrirlos, cerrarlos y que
// suene. El estado de apertura es de PropAnimator; esto lo mueve y avisa.
class PropInteraction {
public:
    PropInteraction(game::PropAnimator& props, const world::NpcCatalog& npcs,
                    game::GameClient& client, SessionAudio& audio);

    // Estado público: todos animan el mismo cofre según lo que dice la vista.
    void observePlaced(const game::LocalWorldView& view, int iteration);

    // Click sobre un NPC sin popup (objeto animado): el contenedor se pide
    // abrir a la fuente; el resto se abre o cierra a mano.
    void clickNpc(const world::NpcDef& npc, const world::NpcCells& cells, int iteration);

    // Abre un mueble contenedor colocado (el cofre) pidiéndoselo a la
    // fuente. Devuelve si el mueble es un contenedor al alcance (el click
    // se consume).
    bool openFurniture(const game::ViewFurniture& furniture);

private:
    bool toggle(const std::string& key, const world::NpcDef& def, int iteration);

    game::PropAnimator& props_;
    const world::NpcCatalog& npcs_;
    game::GameClient& client_;
    SessionAudio& audio_;
    // Sonido del cofre al abrirse y cerrarse.
    std::map<game::PropMotion, sdl::SoundId> sounds_;
};

}  // namespace core
