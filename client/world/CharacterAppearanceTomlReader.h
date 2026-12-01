#pragma once

#include <string>
#include <vector>

#include "toml/TomlDocument.h"
#include "world/CharacterAppearance.h"
#include "world/TomlPath.h"

namespace world {

// Lee la apariencia personalizable del jugador de characters.toml (piel,
// pelo, camisa, pantalón y accesorio, con sus opciones por cara). La usa
// CharacterTomlReader para la tabla `appearance` de cada criatura; la
// animación del cuerpo la sigue leyendo él.
class CharacterAppearanceTomlReader {
public:
    explicit CharacterAppearanceTomlReader(const tomlcfg::TomlDocument& doc);

    // La tabla opcional `base`. Sin tabla devuelve `present = false`
    // (animales).
    AppearanceData read(const std::string& base) const;

private:
    SkinAppearanceData readSkinAppearance(const std::string& base) const;

    AppearanceLayerData readAppearanceLayer(const std::string& base) const;

    AppearanceOption readAppearanceOption(const std::string& optionPath) const;

    // Array plano [col,row,cols,rows, ...] -> lista de regiones.
    std::vector<SheetRegion> readAppearanceRegions(const std::string& path) const;

    std::vector<int> readInts(const std::string& path) const;

    const tomlcfg::TomlDocument& doc_;
    TomlPath path_;
};

}  // namespace world
