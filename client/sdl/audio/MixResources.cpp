#include "sdl/audio/MixResources.h"

namespace sdl {

void ChunkDeleter::operator()(Mix_Chunk* chunk) const { Mix_FreeChunk(chunk); }

void MusicDeleter::operator()(Mix_Music* music) const { Mix_FreeMusic(music); }

}  // namespace sdl
