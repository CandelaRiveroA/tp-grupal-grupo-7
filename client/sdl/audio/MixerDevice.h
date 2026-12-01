#pragma once

namespace sdl {

// Dueño RAII del dispositivo de audio de SDL_mixer: lo abre al construirse
// y lo cierra al destruirse. Quien lo tiene como miembro (AudioPlayer,
// MusicPlayer) no puede dejarlo abierto ni cerrarlo dos veces; SDL_mixer
// cuenta las aperturas, así que cada dueño usa el suyo.
//
// Declarar este miembro ANTES que los chunks y la música que se abren con
// él: C++ destruye al revés, así el dispositivo se cierra último.
class MixerDevice {
public:
    // Lanza SDL2pp::Exception si SDL_mixer no puede abrir el dispositivo.
    MixerDevice();
    ~MixerDevice();

    MixerDevice(const MixerDevice&) = delete;
    MixerDevice& operator=(const MixerDevice&) = delete;
};

}  // namespace sdl
