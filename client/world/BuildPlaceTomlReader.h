#pragma once

#include <array>
#include <string>

#include "toml/TomlDocument.h"
#include "world/BuildPlaceCatalog.h"
#include "world/TomlPath.h"

namespace world {

// Traduce buildplace.toml a un BuildPlaceCatalog (datos puros).
// Mismo patrón que GroundTomlReader / ResourceTomlReader.
class BuildPlaceTomlReader {
public:
    explicit BuildPlaceTomlReader(const tomlcfg::TomlDocument& doc);

    BuildPlaceCatalog read() const;

private:
    // Nombre de tabla del TOML -> estado (tabla, no switch §4).
    // nullptr si el nombre no es un estado conocido.
    const BuildPlaceState* stateFor(const std::string& name) const;

    BuildPlaceVisual readVisual(const std::string& sheet, int cellWidth, int cellHeight,
                                const std::string& base) const;

    const tomlcfg::TomlDocument& doc_;

    // Estado lógico -> tabla del TOML que lo describe.
    struct StateBinding {
        BuildPlaceState state;
        const char* tableKey;
    };

    std::array<StateBinding, 2> stateBindings_;
    // Paths de clave y validación de enteros (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
