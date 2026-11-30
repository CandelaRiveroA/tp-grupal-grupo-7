#pragma once

#include "core/ClientAssets.h"

namespace core {

// Lee todos los archivos de datos de la partida. Cualquier archivo
// ausente o inválido lanza world::ConfigError (el borde de Application lo
// informa).
class ClientAssetsLoader {
public:
    // Las paletas del personaje vienen del recurso Qt embebido: las lee
    // quien tiene Qt y se entregan ya cargadas.
    ClientAssets load(world::CharacterPalettes palettes) const;
};

}  // namespace core
