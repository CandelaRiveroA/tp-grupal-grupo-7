#pragma once

// Parámetros del dispositivo de audio. Los usan AudioPlayer (juego) y
// MusicPlayer (lobby)
#define AUDIO_FREQUENCY 44100
#define AUDIO_CHANNELS 2
#define AUDIO_CHUNK_SIZE 2048
#define AUDIO_MIX_CHANNELS 16

#define AUDIO_LOOP_LOAD_FAILED "AudioPlayer: un efecto en bucle no carga y se omite"
#define AUDIO_LOOP_NO_CHANNEL "AudioPlayer: no hay canal libre para un efecto en bucle"
#define MUSIC_OPEN_FAILED "MusicPlayer: no se pudo abrir el audio, el lobby queda en silencio"
#define MUSIC_TRACK_LOAD_FAILED "MusicPlayer: una pista no carga y se omite"
#define MUSIC_AMBIENCE_LOAD_FAILED "MusicPlayer: una pista ambiente no carga y se omite"
#define MUSIC_PLAY_FAILED "MusicPlayer: no se pudo reproducir la pista"

// Músicas de fondo (relativas a core::soundPath).
#define MUSIC_MENU_THEME_FILE "music/menu_theme.ogg"
#define MUSIC_CHARACTER_SELECT_FILE "music/character_select.ogg"

// Fade in al empezar una pista y fade out al cortarla.
#define MUSIC_FADE_IN_MS 1000
#define MUSIC_FADE_OUT_MS 400


#define MUSIC_VOLUME (MIX_MAX_VOLUME / 2)
