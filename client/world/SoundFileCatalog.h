#pragma once

#include <map>
#include <string>

#include "world/SoundCategory.h"

namespace world {

// Un efecto de sonido declarado en audio/sounds.toml: su archivo (relativo
// a la carpeta de sonidos) y la categoría de volumen a la que pertenece.
struct SoundFile {
    std::string file;
    SoundCategory category;
};

// Los sonidos del juego por nombre TOML. Solo datos: qué nombre es qué
// SoundId lo resuelve el reproductor (sdl::SoundCatalog).
struct SoundFileCatalog {
    std::map<std::string, SoundFile> sounds;
};

}  // namespace world
