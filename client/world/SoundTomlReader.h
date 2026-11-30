#pragma once

#include "toml/TomlDocument.h"
#include "world/SoundFileCatalog.h"

namespace world {

// Traduce audio/sounds.toml ([[sound]] con id, file y category) a un
// SoundFileCatalog. Un id repetido o una categoría desconocida es un
// ConfigError con el path de la entrada.
class SoundTomlReader {
public:
    explicit SoundTomlReader(const tomlcfg::TomlDocument& doc);

    SoundFileCatalog read() const;

private:
    const tomlcfg::TomlDocument& doc_;
};

}  // namespace world
