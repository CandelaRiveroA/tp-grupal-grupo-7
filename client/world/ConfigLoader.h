#pragma once

#include <string>

#include "toml/TomlDocument.h"
#include "world/ConfigError.h"

namespace world {

// Carga un archivo (o un texto) TOML con un lector de dominio: arma el
// TomlDocument, se lo da al Reader y traduce el error de TOML a
// ConfigError. Es el único lugar con ese try/catch: cada configuración
// solo aporta su Reader (TomlDocument -> datos puros con `read()`).
// Es plantilla por necesidad: el resultado es el que devuelve cada Reader.
template <typename Reader>
class ConfigLoader {
public:
    auto loadFromFile(const std::string& path) const {
        return load(path, tomlcfg::TomlDocument::Source::File);
    }

    auto loadFromString(const std::string& toml) const {
        return load(toml, tomlcfg::TomlDocument::Source::Text);
    }

private:
    auto load(const std::string& source, const tomlcfg::TomlDocument::Source kind) const {
        try {
            const tomlcfg::TomlDocument doc(source, kind);
            return Reader(doc).read();
        } catch (const tomlcfg::TomlError& error) {
            throw ConfigError(error);
        }
    }
};

}  // namespace world
