#include "sdl/audio/MusicPlayer.h"

#include <map>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "core/Constants.h"
#include "sdl/audio/AudioConfig.h"

namespace sdl {

MusicPlayer::MusicPlayer(): device_(), tracks_{}, files_{}, current_(nullptr) {
    try {
        device_.emplace();
    } catch (const SDL2pp::Exception&) {
        logger_.warning(MUSIC_OPEN_FAILED);
        logger_.warning(Mix_GetError());
        return;
    }
    Mix_VolumeMusic(MUSIC_VOLUME);
    loadTracks();
}

void MusicPlayer::loadTracks() {
    const std::map<core::MusicTrack, std::string> files = {
            {core::MusicTrack::MenuTheme, MUSIC_MENU_THEME_FILE},
            {core::MusicTrack::CharacterSelect, MUSIC_CHARACTER_SELECT_FILE},
    };
    for (const auto& entry: files) {
        MusicPtr music(Mix_LoadMUS(core::soundPath(entry.second).c_str()));
        if (!music) {
            logger_.warning(MUSIC_TRACK_LOAD_FAILED);
            logger_.warning(Mix_GetError());
            continue;
        }
        tracks_[entry.first] = std::move(music);
    }
}

MusicPlayer::~MusicPlayer() {
    // Cortar la música ANTES de que los miembros liberen las pistas.
    if (opened()) {
        Mix_HaltMusic();
    }
}

bool MusicPlayer::opened() const { return device_.has_value(); }

void MusicPlayer::play(core::MusicTrack track) {
    const auto found = tracks_.find(track);
    if (!opened() || found == tracks_.end()) {
        return;
    }
    start(found->second.get());
}

void MusicPlayer::playFile(const std::string& file) {
    if (!opened()) {
        return;
    }
    auto found = files_.find(file);
    if (found == files_.end()) {
        MusicPtr loaded(Mix_LoadMUS(core::soundPath(file).c_str()));
        if (!loaded) {
            logger_.warning(MUSIC_AMBIENCE_LOAD_FAILED);
            logger_.warning(Mix_GetError());
        }
        found = files_.emplace(file, std::move(loaded)).first;
    }
    if (found->second) {
        start(found->second.get());
    }
}

void MusicPlayer::start(Mix_Music* music) {
    const bool alreadyPlaying =
            music == current_ && Mix_PlayingMusic() == 1 && Mix_FadingMusic() != MIX_FADING_OUT;
    if (alreadyPlaying) {
        return;
    }

    // Mix_FadeInMusic espera en un bucle de 100 ms si hay un fade out en
    // curso; cortarlo antes evita trabar la UI al entrar y salir rápido.
    Mix_HaltMusic();
    if (Mix_FadeInMusic(music, -1, MUSIC_FADE_IN_MS) < 0) {
        logger_.warning(MUSIC_PLAY_FAILED);
        logger_.warning(Mix_GetError());
        current_ = nullptr;
        return;
    }
    current_ = music;
}

void MusicPlayer::stop() {
    if (!opened()) {
        return;
    }
    Mix_FadeOutMusic(MUSIC_FADE_OUT_MS);
}

}  // namespace sdl
