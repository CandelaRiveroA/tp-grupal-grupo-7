#pragma once

#include <array>
#include <string>

#include "toml/TomlDocument.h"
#include "world/DialogCatalog.h"
#include "world/TomlPath.h"

namespace world {

// Traduce ui/dialogs.toml a un DialogCatalog (datos puros). Mismo patrón
// que CursorTomlReader: clase propia, claves como constantes en el .cpp,
// sin funciones libres. Las hojas/celdas se leen con el parser compartido
// (SpriteVisual / SheetCell).
class DialogTomlReader {
public:
    explicit DialogTomlReader(const tomlcfg::TomlDocument& doc);

    DialogCatalog read() const;

private:
    DialogAnimation readAnimation(const std::string& base) const;
    DialogData readDialog(const std::string& base) const;
    PixelPoint readOffset(const std::string& key) const;

    const tomlcfg::TomlDocument& doc_;

    // Indicación -> tabla del TOML que la describe. Sumar una indicación =
    // una fila acá + su entrada en dialogs.toml; el dibujo no cambia.
    struct IndicationBinding {
        Indication kind;
        const char* tableKey;
        // Las indicaciones nuevas son opcionales: un TOML viejo sigue
        // cargando. Las históricas son obligatorias.
        bool required;
    };

    std::array<IndicationBinding, 4> indicationBindings_;
    // Paths de clave y validación de enteros (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
