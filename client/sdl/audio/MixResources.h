#pragma once

#include <memory>

#include <SDL2/SDL_mixer.h>

namespace sdl {

// Libera un efecto de sonido de SDL_mixer.
struct ChunkDeleter {
    void operator()(Mix_Chunk* chunk) const;
};

// Libera una pista de música de SDL_mixer.
struct MusicDeleter {
    void operator()(Mix_Music* music) const;
};

// Efecto y pista con dueño único: se liberan solos, también si el
// constructor de quien los guarda falla a mitad de camino (RAII).
using ChunkPtr = std::unique_ptr<Mix_Chunk, ChunkDeleter>;
using MusicPtr = std::unique_ptr<Mix_Music, MusicDeleter>;

}  // namespace sdl
