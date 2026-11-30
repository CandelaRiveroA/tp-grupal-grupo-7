#include "world/BuildPlaceTomlReader.h"

#include <algorithm>
#include <array>

#include "world/BuildPlaceKeys.h"
#include "world/ConfigError.h"

namespace world {

using Kind = ConfigErrorKind;

BuildPlaceTomlReader::BuildPlaceTomlReader(const tomlcfg::TomlDocument& doc):
        doc_(doc),
        stateBindings_{{
                {BuildPlaceState::Available, "available"},
                {BuildPlaceState::Placed, "placed"},
        }} {}

const BuildPlaceState* BuildPlaceTomlReader::stateFor(const std::string& name) const {
    const auto it =
            std::find_if(stateBindings_.begin(), stateBindings_.end(),
                         [&name](const StateBinding& binding) { return name == binding.tableKey; });
    return it == stateBindings_.end() ? nullptr : &it->state;
}

BuildPlaceVisual BuildPlaceTomlReader::readVisual(const std::string& sheet, int cellWidth,
                                                  int cellHeight, const std::string& base) const {
    // Bloque [col, row, cols, rows] en celdas de la hoja: el cuadrado
    // completo (composición fija), con su esquina sup-izq en sprite.
    const std::string blockPath = path_.join(base, kBuildPlaceBlock);
    const std::array<int, 4> block = doc_.getIntArray<4>(blockPath);
    if (block[0] < 0 || block[1] < 0 || block[2] <= 0 || block[3] <= 0) {
        throw ConfigError(Kind::InvalidValue, blockPath);
    }

    BuildPlaceVisual visual;
    visual.sprite.sheetImage = sheet;
    visual.sprite.cellWidth = cellWidth;
    visual.sprite.cellHeight = cellHeight;
    visual.sprite.col = block[0];
    visual.sprite.row = block[1];
    visual.cols = block[2];
    visual.rows = block[3];

    const std::string scalePath = path_.join(base, kBuildPlaceScale);
    if (doc_.hasKey(scalePath)) {
        visual.scale = doc_.getDouble(scalePath);
        if (visual.scale <= 0.0) {
            throw ConfigError(Kind::InvalidValue, scalePath);
        }
    }
    return visual;
}

BuildPlaceCatalog BuildPlaceTomlReader::read() const {
    const std::string sheetPath = kBuildPlaceSheetImage;
    const std::string sheet = doc_.getString(sheetPath);
    if (sheet.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string cellPath = kBuildPlaceSheetCell;
    const std::array<int, 2> cell = doc_.getIntArray<2>(cellPath);
    if (cell[0] <= 0 || cell[1] <= 0) {
        throw ConfigError(Kind::InvalidValue, cellPath);
    }

    // Cada subtabla de states es un estado por su nombre (el
    // vocabulario de world::BuildPlaceState). Lo que no se conoce es un
    // error de configuración, no se ignora en silencio.
    BuildPlaceCatalog catalog;
    for (const std::string& name: doc_.subtableKeys(kBuildPlaceStates)) {
        const BuildPlaceState* state = stateFor(name);
        if (state == nullptr) {
            throw ConfigError(Kind::InvalidValue, path_.join(kBuildPlaceStates, name));
        }
        catalog.setState(*state,
                         readVisual(sheet, cell[0], cell[1], path_.join(kBuildPlaceStates, name)));
    }
    // Opacidad de la vista previa de un mueble (opcional; default del catálogo).
    if (doc_.hasKey(kBuildPlaceGhostAlpha)) {
        const int alpha = doc_.getInt(kBuildPlaceGhostAlpha);
        if (alpha < 0 || alpha > 255) {
            throw ConfigError(Kind::InvalidValue, kBuildPlaceGhostAlpha);
        }
        catalog.setGhostAlpha(alpha);
    }
    if (doc_.hasKey(kBuildPlaceGhostPush)) {
        const double push = doc_.getDouble(kBuildPlaceGhostPush);
        if (push < 0.0) {
            throw ConfigError(Kind::InvalidValue, kBuildPlaceGhostPush);
        }
        catalog.setGhostPush(push);
    }
    return catalog;
}

}  // namespace world
