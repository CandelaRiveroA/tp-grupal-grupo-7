#include "world/GroundTomlReader.h"

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

#include "world/ConfigError.h"
#include "world/GroundKeys.h"
#include "world/WorldConstants.h"

namespace world {

using Kind = ConfigErrorKind;

GroundTomlReader::GroundTomlReader(const tomlcfg::TomlDocument& doc):
        doc_(doc),
        groundBindings_{{
                {GroundConsequence::Dug, "dug"},
                {GroundConsequence::Watered, "watered"},
                {GroundConsequence::Blood, "blood"},
        }},
        pieceBindings_{{
                {"isolated", 0},
                {"h_left", kNeighborEast},
                {"h_right", kNeighborWest},
                {"h_middle", kNeighborEast | kNeighborWest},
                {"v_top", kNeighborSouth},
                {"v_bottom", kNeighborNorth},
                {"v_middle", kNeighborNorth | kNeighborSouth},
                {"corner_top_left", kNeighborEast | kNeighborSouth},
                {"corner_top_right", kNeighborWest | kNeighborSouth},
                {"corner_bottom_left", kNeighborNorth | kNeighborEast},
                {"corner_bottom_right", kNeighborNorth | kNeighborWest},
                {"edge_top", kNeighborEast | kNeighborSouth | kNeighborWest},
                {"edge_bottom", kNeighborNorth | kNeighborEast | kNeighborWest},
                {"edge_left", kNeighborNorth | kNeighborSouth | kNeighborEast},
                {"edge_right", kNeighborNorth | kNeighborSouth | kNeighborWest},
                {"interior", kNeighborNorth | kNeighborEast | kNeighborSouth | kNeighborWest},
        }} {}

const GroundConsequence* GroundTomlReader::consequenceFor(const std::string& name) const {
    const auto it = std::find_if(
            groundBindings_.begin(), groundBindings_.end(),
            [&name](const GroundBinding& binding) { return name == binding.tableKey; });
    return it == groundBindings_.end() ? nullptr : &it->consequence;
}

const std::uint8_t* GroundTomlReader::maskFor(const std::string& role) const {
    const auto it =
            std::find_if(pieceBindings_.begin(), pieceBindings_.end(),
                         [&role](const PieceBinding& binding) { return role == binding.role; });
    return it == pieceBindings_.end() ? nullptr : &it->mask;
}

SpriteVisual GroundTomlReader::readSprite(const std::string& sheet, int cellWidth, int cellHeight,
                                          const std::string& cellPath) const {
    const SheetCell cell(doc_, cellPath);
    SpriteVisual visual;
    visual.sheetImage = sheet;
    visual.cellWidth = cellWidth;
    visual.cellHeight = cellHeight;
    visual.col = cell.col;
    visual.row = cell.row;
    return visual;
}

void GroundTomlReader::readSpriteExtras(const std::string& base, SpriteVisual& sprite) const {
    // block = [cols, rows]: el sprite es un BLOQUE de celdas (la
    // salpicadura de la sangre arma sus gotas en una región 4x3).
    // Opcional; sin la clave, una celda.
    const std::string blockPath = path_.join(base, kGroundBlock);
    if (doc_.hasKey(blockPath)) {
        const std::array<int, 2> block = doc_.getIntArray<2>(blockPath);
        if (block[0] <= 0 || block[1] <= 0) {
            throw ConfigError(Kind::InvalidValue, blockPath);
        }
        sprite.cols = block[0];
        sprite.rows = block[1];
    }
    // tint = [r, g, b]: recoloreo del sprite (los blancos de la hoja
    // de la sangre salen bordó). Opcional.
    const std::string tintPath = path_.join(base, kGroundTint);
    if (doc_.hasKey(tintPath)) {
        const std::array<int, 3> tint = doc_.getIntArray<3>(tintPath);
        if (tint[0] < 0 || tint[0] > 255 || tint[1] < 0 || tint[1] > 255 || tint[2] < 0 ||
            tint[2] > 255) {
            throw ConfigError(Kind::InvalidValue, tintPath);
        }
        sprite.tint = Color{tint[0], tint[1], tint[2], 255};
    }
    // drawn = [w, h]: tamaño en el mapa (sin la clave, el sprite cubre
    // la celda entera). Opcional.
    const std::string drawnPath = path_.join(base, kGroundDrawn);
    if (doc_.hasKey(drawnPath)) {
        const std::array<int, 2> drawn = doc_.getIntArray<2>(drawnPath);
        if (drawn[0] <= 0 || drawn[1] <= 0) {
            throw ConfigError(Kind::InvalidValue, drawnPath);
        }
        sprite.drawnWidth = drawn[0];
        sprite.drawnHeight = drawn[1];
    }
}

void GroundTomlReader::readPieces(const std::string& tilesPath, const std::string& sheet,
                                  int cellWidth, int cellHeight, GroundVisual& visual) const {
    if (!doc_.hasKey(tilesPath)) {
        return;
    }
    // Cada clave es una pieza por su nombre (el vocabulario de
    // pieceBindings_); lo que no se conoce es error, no se ignora.
    // Cada valor es la lista de sus variantes dibujadas (1 o más).
    for (const std::string& role: doc_.subtableKeys(tilesPath)) {
        const std::uint8_t* mask = maskFor(role);
        const std::string rolePath = path_.join(tilesPath, role);
        if (mask == nullptr) {
            throw ConfigError(Kind::InvalidValue, rolePath);
        }
        const std::size_t count = doc_.arraySize(rolePath);
        if (count == 0) {
            throw ConfigError(Kind::InvalidValue, rolePath);
        }
        std::vector<SpriteVisual> variants;
        for (std::size_t i = 0; i < count; ++i) {
            variants.push_back(readSprite(sheet, cellWidth, cellHeight, path_.index(rolePath, i)));
        }
        visual.pieces.emplace(*mask, std::move(variants));
    }
}

GroundCatalog GroundTomlReader::read() const {
    const std::string sheetPath = kGroundSheetImage;
    const std::string sheet = doc_.getString(sheetPath);
    if (sheet.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string cellPath = kGroundSheetCell;
    const std::array<int, 2> cell = doc_.getIntArray<2>(cellPath);
    if (cell[0] <= 0 || cell[1] <= 0) {
        throw ConfigError(Kind::InvalidValue, cellPath);
    }

    // Cada subtabla de ground es una consecuencia por su nombre (el
    // vocabulario de world::GroundConsequence). Lo que no se conoce es
    // un error de configuración, no se ignora en silencio.
    GroundCatalog catalog;
    for (const std::string& name: doc_.subtableKeys(kGround)) {
        const GroundConsequence* consequence = consequenceFor(name);
        if (consequence == nullptr) {
            throw ConfigError(Kind::InvalidValue, path_.join(kGround, name));
        }
        const std::string base = path_.join(kGround, name);
        // Hoja propia OPCIONAL de la consecuencia (la sangre vive en
        // Animations.png, no en hoeDirt): `image` + `cell` la
        // declaran; sin ellas se usa la hoja global.
        std::string consequenceSheet = sheet;
        int cellWidth = cell[0];
        int cellHeight = cell[1];
        const std::string imagePath = path_.join(base, kGroundImage);
        if (doc_.hasKey(imagePath)) {
            consequenceSheet = doc_.getString(imagePath);
            if (consequenceSheet.empty()) {
                throw ConfigError(Kind::InvalidValue, imagePath);
            }
            const std::string ownCellPath = path_.join(base, kGroundCell);
            const std::array<int, 2> ownCell = doc_.getIntArray<2>(ownCellPath);
            if (ownCell[0] <= 0 || ownCell[1] <= 0) {
                throw ConfigError(Kind::InvalidValue, ownCellPath);
            }
            cellWidth = ownCell[0];
            cellHeight = ownCell[1];
        }
        GroundVisual visual;
        visual.sprite = readSprite(consequenceSheet, cellWidth, cellHeight,
                                   path_.join(base, kGroundSprite));
        readSpriteExtras(base, visual.sprite);
        readPieces(path_.join(base, kGroundTiles), consequenceSheet, cellWidth, cellHeight, visual);
        catalog.setConsequence(*consequence, std::move(visual));
    }
    return catalog;
}

}  // namespace world
