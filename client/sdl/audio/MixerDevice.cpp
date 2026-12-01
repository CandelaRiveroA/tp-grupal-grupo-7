#include "sdl/audio/MixerDevice.h"

#include <SDL2/SDL_mixer.h>
#include <SDL2pp/SDL2pp.hh>

#include "sdl/audio/AudioConfig.h"

namespace sdl {

MixerDevice::MixerDevice() {
    if (Mix_OpenAudio(AUDIO_FREQUENCY, MIX_DEFAULT_FORMAT, AUDIO_CHANNELS, AUDIO_CHUNK_SIZE) < 0) {
        throw SDL2pp::Exception("Mix_OpenAudio");
    }
}

MixerDevice::~MixerDevice() { Mix_CloseAudio(); }

}  // namespace sdl
