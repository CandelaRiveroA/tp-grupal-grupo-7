#include "AudioPlayer.h"

#include <SDL2pp/SDL2pp.hh>

#include "core/Constants.h"
#include "sdl/audio/AudioConfig.h"

namespace sdl {

AudioPlayer::AudioPlayer()
	: chunks_{},
	  cueSounds_{{ {game::CueKind::ChickenCluck, SoundId::ChickenCluck},
		       {game::CueKind::CowMoo, SoundId::CowMoo} }} {
	if (Mix_OpenAudio(AUDIO_FREQUENCY, MIX_DEFAULT_FORMAT, AUDIO_CHANNELS,
			  AUDIO_CHUNK_SIZE) < 0) {
		throw SDL2pp::Exception("Mix_OpenAudio");
	}
	Mix_AllocateChannels(AUDIO_MIX_CHANNELS);

	for (int i = 0; i < kSoundCount; ++i) {
		const SoundSpec& spec = sounds_.spec(static_cast<SoundId>(i));
		if (spec.category != SoundCategory::Sfx) {
			continue;
		}
		const std::string path = core::soundPath(spec.file);
		Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
		if (chunk == nullptr) {
			Mix_CloseAudio();
			throw SDL2pp::Exception("Mix_LoadWAV");
		}
		chunks_[static_cast<std::size_t>(i)] = chunk;
	}
}

AudioPlayer::~AudioPlayer() {
	for (Mix_Chunk* chunk : chunks_) {
		Mix_FreeChunk(chunk);
	}
	for (const auto& entry : loopChunks_) {
		Mix_FreeChunk(entry.second);
	}
	Mix_CloseAudio();
}

void AudioPlayer::playLoop(const std::string& file) {
	if (loopChannels_.count(file) != 0) {
		return;
	}
	auto found = loopChunks_.find(file);
	if (found == loopChunks_.end()) {
		Mix_Chunk* loaded = Mix_LoadWAV(core::soundPath(file).c_str());
		if (loaded == nullptr) {
			logger_.warning(AUDIO_LOOP_LOAD_FAILED);
			logger_.warning(Mix_GetError());
		}
		found = loopChunks_.emplace(file, loaded).first;
	}
	if (found->second == nullptr) {
		return;
	}
	const int channel = Mix_PlayChannel(-1, found->second, -1);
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
	Mix_Chunk* chunk = chunks_[static_cast<std::size_t>(id)];
	if (chunk == nullptr) {
		return;
	}
	Mix_PlayChannel(-1, chunk, 0);
}

void AudioPlayer::playCue(game::CueKind cue) {
	for (const auto& [mapsCue, sound] : cueSounds_) {
		if (mapsCue == cue) {
			play(sound);
			return;
		}
	}
	// Cue sin mapeo: se ignora.
}

}
