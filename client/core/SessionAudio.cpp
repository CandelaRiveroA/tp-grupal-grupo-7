#include "core/SessionAudio.h"

#include "game/GameConstants.h"
#include "sdl/audio/AudioPlayer.h"
#include "world/EntityAppearance.h"

namespace core {

SessionAudio::SessionAudio(sdl::AudioPlayer& audio, const world::CharacterCatalog& characters,
                           const world::ObtainedSoundCatalog& obtainedSounds,
                           const ActionSoundTable& actionSounds):
        audio_(audio),
        characters_(characters),
        actionSounds_(characters, actionSounds),
        sessionSounds_(obtainedSounds),
        resourceSounds_{
                {game::ResourceAudioEvent::Hit, sdl::SoundId::MineralHit},
                {game::ResourceAudioEvent::Broke, sdl::SoundId::MineralCrack},
        },
        commandSounds_{
                {game::InputCommand::Kind::ToggleSettings, sdl::SoundId::Cancel},
                {game::InputCommand::Kind::ChatCancel, sdl::SoundId::Cancel},
        } {}

void SessionAudio::observeState(const game::LocalWorldView& state) {
    for (const sdl::SoundId sound: sessionSounds_.soundsFor(state)) {
        audio_.play(sound);
    }
}

void SessionAudio::observeWorld(const game::LocalWorldView& state,
                                const game::LocalWorldView& presentation,
                                const game::ViewMotion& motion, const int iteration) {
    observeLocalPlayer(state, motion, iteration);

    // Un sonido por cada acción que ACABA de empezar (el daño recibido:
    // golpe al jugador o al enemigo, según la criatura), o al entrar a
    // su último cuadro (el momento lo decide la tabla de ActionSounds).
    // Va sobre la vista de PRESENTACIÓN: así suenan también las
    // acciones locales.
    for (const sdl::SoundId sound: actionSounds_.update(presentation, iteration)) {
        audio_.play(sound);
    }

    // Un sonido por impacto confirmado, aunque el aspecto no cambie.
    for (const auto event: resourceAudioCue_.update(state.resourceHits)) {
        const auto sound = resourceSounds_.find(event);
        if (sound != resourceSounds_.end()) {
            audio_.play(sound->second);
        }
    }

    // Cacareo y mugido: los agenda la presentación, el servidor no sabe
    // de sonidos.
    for (const game::ViewSoundEvent& event: ambientSounds_.update(state.entities, iteration)) {
        audio_.playCue(event.cue);
    }
}

void SessionAudio::observeLocalPlayer(const game::LocalWorldView& state,
                                      const game::ViewMotion& motion, const int iteration) {
    const game::ViewEntity* local = state.localPlayer();
    if (local == nullptr) {
        return;
    }
    const world::CreatureData& creature = characters_.dataFor(local->kind);
    const world::AppearanceResolver resolver(creature);
    const int walkFrame =
            resolver.frameIndexFor(local->facing, world::ActionKind::Walk,
                                   motion.animationTickFor(game::kLocalPlayerIndex, iteration));
    const bool walking = motion.isWalking(game::kLocalPlayerIndex, iteration, local->moving);
    if (footstepCue_.update(walking, walkFrame)) {
        audio_.play(sdl::SoundId::Step);
    }
    if (const std::optional<sdl::SoundId> sound = toolUseSounds_.update(local->activeTool)) {
        audio_.play(*sound);
    }
}

void SessionAudio::onCommand(const game::InputCommand& command) {
    const auto sound = commandSounds_.find(command.kind);
    if (sound != commandSounds_.end()) {
        audio_.play(sound->second);
    }
}

void SessionAudio::play(const sdl::SoundId sound) { audio_.play(sound); }

void SessionAudio::stop(const sdl::SoundId sound) { audio_.stop(sound); }

}  // namespace core
