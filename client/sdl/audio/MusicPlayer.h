#pragma once

#include <map>
#include <optional>
#include <string>

#include <SDL2/SDL_mixer.h>

#include "core/AmbienceMusic.h"
#include "core/MusicControl.h"
#include "core/MusicTrack.h"
#include "sdl/audio/MixResources.h"
#include "sdl/audio/MixerDevice.h"
#include "sdl/log/Logger.h"

namespace sdl {

// Reproduce la música de fondo. El dispositivo y las pistas tienen dueño
// RAII; si el dispositivo no abre, el reproductor queda en silencio.
class MusicPlayer: public core::MusicControl, public core::AmbienceMusic {
public:
    MusicPlayer();
    ~MusicPlayer() override;

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

    void play(core::MusicTrack track) override;
    void playFile(const std::string& file) override;
    void stop() override;

private:
    void loadTracks();
    void start(Mix_Music* music);

    // ¿Hay dispositivo abierto? Sin él todo lo demás se ignora.
    bool opened() const;

    // OJO con el orden: el dispositivo se declara PRIMERO para que se
    // cierre ÚLTIMO, después de liberar las pistas.
    std::optional<MixerDevice> device_;
    std::map<core::MusicTrack, MusicPtr> tracks_;
    // Un archivo que no carga queda como nullptr para no reintentarlo.
    std::map<std::string, MusicPtr> files_;
    // La pista que suena (no es dueño: las pistas viven en tracks_/files_).
    Mix_Music* current_;
    Logger logger_;
};

}  // namespace sdl
