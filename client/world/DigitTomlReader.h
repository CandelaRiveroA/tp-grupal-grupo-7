#pragma once

#include <string>

#include "toml/TomlDocument.h"
#include "world/DigitCatalog.h"
#include "world/TomlPath.h"

namespace world {

// Traduce digits.toml a un DigitCatalog (datos puros). Mismo patrón que
// Resource/Inventory TomlReader: clase propia, claves como constantes en
// el .cpp, sin funciones libres.
class DigitTomlReader {
public:
    explicit DigitTomlReader(const tomlcfg::TomlDocument& doc);

    DigitCatalog read() const;

private:
    const tomlcfg::TomlDocument& doc_;
    // Paths de clave y validación de enteros (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
