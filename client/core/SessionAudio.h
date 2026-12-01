#pragma once

#include <map>

#include "core/ActionSounds.h"
#include "core/SessionSounds.h"
#include "core/ToolUseSounds.h"
#include "game/AmbientSoundScheduler.h"
#include "game/FootstepCue.h"
#include "game/InputCommand.h"
#include "game/LocalWorldView.h"
#include "game/ResourceAudioCue.h"
#include "game/ViewMotion.h"
#include "sdl/audio/AudioCatalog.h"
#include "world/CharacterCatalog.h"
#include "world/ObtainedSoundCatalog.h"

namespace sdl {
class AudioPlayer;
}

namespace core {

// Los sonidos que NACEN del estado de la partida: pasos, herramienta,
// acciones, impactos en recursos, lo obtenido y los ambientales de los
// animales. Es el único que decide qué suena a partir de la vista; el
// reproductor (AudioPlayer) solo reproduce.
class SessionAudio {
public:
    SessionAudio(sdl::AudioPlayer& audio, const world::CharacterCatalog& characters,
                 const world::ObtainedSoundCatalog& obtainedSounds,
                 const ActionSoundTable& actionSounds);

    // Lo que suena con solo mirar el estado, esté o no el mundo a la vista
    // (los avisos de lo obtenido).
    void observeState(const game::LocalWorldView& state);

    // Lo que suena mientras se juega: pasos y golpes del jugador local,
    // acciones de las entidades, impactos y ambientales. `presentation`
    // es la vista con las poses locales aplicadas.
    void observeWorld(const game::LocalWorldView& state, const game::LocalWorldView& presentation,
                      const game::ViewMotion& motion, int iteration);

    // El sonido propio de un comando de input, si tiene (hoy ESC).
    void onCommand(const game::InputCommand& command);

    // Un sonido suelto, para quien lo decide por su cuenta.
    void play(sdl::SoundId sound);

    // Corta un sonido suelto que sigue sonando.
    void stop(sdl::SoundId sound);

private:
    void observeLocalPlayer(const game::LocalWorldView& state, const game::ViewMotion& motion,
                            int iteration);

    sdl::AudioPlayer& audio_;
    const world::CharacterCatalog& characters_;

    game::FootstepCue footstepCue_;
    ToolUseSounds toolUseSounds_;
    ActionSounds actionSounds_;
    game::ResourceAudioCue resourceAudioCue_;
    game::AmbientSoundScheduler ambientSounds_;
    SessionSounds sessionSounds_;

    // Sonido por cada evento de recurso confirmado y por cada comando de
    // input que lo tiene. Son datos: se arman una vez en el constructor.
    std::map<game::ResourceAudioEvent, sdl::SoundId> resourceSounds_;
    std::map<game::InputCommand::Kind, sdl::SoundId> commandSounds_;
};

}  // namespace core
