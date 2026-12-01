#pragma once

#include <map>
#include <utility>
#include <vector>

#include "core/ActionSoundTable.h"
#include "game/ActionStartCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "world/CharacterAppearance.h"
#include "world/CharacterCatalog.h"

namespace core {

// Qué suena al EMPEZAR cada acción de cada criatura (el daño recibido
// del jugador suena distinto al de un enemigo). Combina el detector de
// flanco (game::ActionStartCue: una vez por inicio) con la tabla
// (criatura, acción) -> sonido y su momento (audio/actions.toml). Un par
// sin fila no suena. Sumar el sonido de una acción = una fila del TOML. Espejo de
// ToolUseSounds, que es por herramienta en vez de por acción.
//
// El momento `LastFrame` se agenda desde los MISMOS datos de la acción
// (frames x frame_ticks de characters.toml, contrato §10): si se cambia
// el ritmo del ataque, el sonido sigue sincronizado. Si la acción se
// interrumpe antes del último cuadro, el sonido pendiente se descarta.
class ActionSounds {
public:
    // characters: los datos de las acciones (para el momento LastFrame).
    // table: qué suena en cada acción (audio/actions.toml).
    ActionSounds(const world::CharacterCatalog& characters, const ActionSoundTable& table);

    // view = la vista de este tick (la de presentación: así también
    // suenan las acciones locales). Devuelve los sonidos a reproducir
    // en este tick; si varias entidades emiten el MISMO sonido, suena
    // una sola vez.
    std::vector<sdl::SoundId> update(const game::LocalWorldView& view, int iteration);

private:
    // Sonido agendado por un frame futuro (momento LastFrame).
    struct PendingSound {
        int entityId;
        world::ActionKind action;
        int dueIteration;
        sdl::SoundId sound;
    };

    // Tick en que la animación entra a su último cuadro, relativo al
    // inicio de la acción (0 si la acción no tiene datos: suena de una).
    int lastFrameTick(const game::ActionStart& start) const;

    const world::CharacterCatalog& characters_;
    game::ActionStartCue cue_;
    ActionSoundTable table_;
    std::vector<PendingSound> pending_;
};

}  // namespace core
