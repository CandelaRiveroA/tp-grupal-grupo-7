#pragma once

#include <array>
#include <string>

#include "toml/TomlDocument.h"
#include "world/CursorCatalog.h"

namespace world {

// Traduce ui/cursors.toml a un CursorCatalog (datos puros). Mismo patrón
// que DigitTomlReader: clase propia, claves como constantes en el .cpp,
// sin funciones libres. Los sprites de cada variante se leen con el
// parser compartido (SpriteVisual).
class CursorTomlReader {
public:
    explicit CursorTomlReader(const tomlcfg::TomlDocument& doc);

    CursorCatalog read() const;

private:
    const tomlcfg::TomlDocument& doc_;

    // Variante del cursor -> tabla del TOML que la describe. Sumar una
    // variante = una fila acá + su entrada en cursors.toml.
    struct CursorBinding {
        CursorKind kind;
        const char* tableKey;
        // Las variantes nuevas son opcionales: un TOML viejo sigue cargando
        // (y el painter cae a otra variante). Las históricas son obligatorias.
        bool required;
    };

    std::array<CursorBinding, 4> cursorBindings_;
};

}  // namespace world
