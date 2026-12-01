#pragma once

#include <array>
#include <map>
#include <string>

#include <SDL2/SDL_mixer.h>

#include "game/SoundCue.h"
#include "sdl/audio/AudioCatalog.h"
#include "sdl/audio/MixResources.h"
#include "sdl/audio/MixerDevice.h"
#include "sdl/log/Logger.h"

namespace sdl {

// Reproduce los efectos de sonido del juego. Todo lo que abre SDL_mixer
// (dispositivo y efectos) tiene dueño RAII: no hay destructor manual.
class AudioPlayer {
public:
    explicit AudioPlayer(const SoundCatalog& sounds);

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;

    void play(SoundId id);

    // Corta el sonido si sigue sonando en el canal donde se reprodujo por
    // última vez; si el canal ya pasó a otro efecto, no hace nada.
    void stop(SoundId id);

    void playCue(game::CueKind cue);

    void playLoop(const std::string& file);

    void stopLoop(const std::string& file);

private:
    // Cada efecto que se carga al arrancar; los no-Sfx quedan en nullptr.
    void loadEffects();

    // OJO con el orden: el dispositivo se declara PRIMERO para que se
    // cierre ÚLTIMO, después de liberar los efectos.
    MixerDevice device_;
    SoundCatalog sounds_;

    std::array<ChunkPtr, kSoundCount> chunks_;
    // Canal del último play de cada sonido (kNoChannel = sin canal).
    std::array<int, kSoundCount> channels_;

    // Qué sonido corresponde a cada cue (convención §4: tabla, no cadena).
    std::map<game::CueKind, SoundId> cueSounds_;

    // Un archivo que no carga queda como nullptr para no reintentarlo.
    std::map<std::string, ChunkPtr> loopChunks_;
    std::map<std::string, int> loopChannels_;
    Logger logger_;
};

}  // namespace sdl
