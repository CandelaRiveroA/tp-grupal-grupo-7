#include "AudioPlayer.h"

#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "core/Constants.h"
#include "sdl/audio/AudioConfig.h"
#include "sdl/audio/AudioConstants.h"

namespace sdl {

AudioPlayer::AudioPlayer(const SoundCatalog& sounds):
        device_(),
        sounds_(sounds),
        chunks_{},
        channels_{},
        cueSounds_{{game::CueKind::ChickenCluck, SoundId::ChickenCluck},
                   {game::CueKind::CowMoo, SoundId::CowMoo}} {
    channels_.fill(kNoChannel);
    Mix_AllocateChannels(AUDIO_MIX_CHANNELS);
    loadEffects();
}

void AudioPlayer::loadEffects() {
    for (int i = 0; i < kSoundCount; ++i) {
        const SoundSpec& spec = sounds_.spec(static_cast<SoundId>(i));
        if (spec.category != SoundCategory::Sfx) {
            continue;
        }
        ChunkPtr chunk(Mix_LoadWAV(core::soundPath(spec.file).c_str()));
        if (!chunk) {
            // Los efectos ya cargados y el dispositivo se liberan solos.
            throw SDL2pp::Exception("Mix_LoadWAV");
        }
        chunks_[static_cast<std::size_t>(i)] = std::move(chunk);
    }
}

void AudioPlayer::playLoop(const std::string& file) {
    if (loopChannels_.count(file) != 0) {
        return;
    }
    auto found = loopChunks_.find(file);
    if (found == loopChunks_.end()) {
        ChunkPtr loaded(Mix_LoadWAV(core::soundPath(file).c_str()));
        if (!loaded) {
            logger_.warning(AUDIO_LOOP_LOAD_FAILED);
            logger_.warning(Mix_GetError());
        }
        found = loopChunks_.emplace(file, std::move(loaded)).first;
    }
    if (!found->second) {
        return;
    }
    const int channel = Mix_PlayChannel(-1, found->second.get(), -1);
    if (channel < 0) {
        logger_.warning(AUDIO_LOOP_NO_CHANNEL);
        logger_.warning(Mix_GetError());
        return;
    }
    loopChannels_[file] = channel;
}

void AudioPlayer::stopLoop(const std::string& file) {
    const auto found = loopChannels_.find(file);
    if (found == loopChannels_.end()) {
        return;
    }
    Mix_HaltChannel(found->second);
    loopChannels_.erase(found);
}

void AudioPlayer::play(SoundId id) {
    const ChunkPtr& chunk = chunks_[static_cast<std::size_t>(id)];
    if (!chunk) {
        return;
    }
    channels_[static_cast<std::size_t>(id)] = Mix_PlayChannel(kNoChannel, chunk.get(), 0);
}

void AudioPlayer::stop(const SoundId id) {
    const std::size_t index = static_cast<std::size_t>(id);
    const int channel = channels_[index];
    const ChunkPtr& chunk = chunks_[index];
    if (channel == kNoChannel || !chunk) {
        return;
    }
    if (Mix_Playing(channel) != 0 && Mix_GetChunk(channel) == chunk.get()) {
        Mix_HaltChannel(channel);
    }
    channels_[index] = kNoChannel;
}

void AudioPlayer::playCue(game::CueKind cue) {
    const auto sound = cueSounds_.find(cue);
    if (sound == cueSounds_.end()) {
        // Cue sin mapeo: se ignora.
        return;
    }
    play(sound->second);
}

}  // namespace sdl
