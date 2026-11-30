#include "world/CharacterAppearanceTomlReader.h"

#include "world/CharacterKeys.h"
#include "world/ConfigError.h"

namespace world {

using Kind = ConfigErrorKind;

CharacterAppearanceTomlReader::CharacterAppearanceTomlReader(const tomlcfg::TomlDocument& doc):
        doc_(doc) {}

std::vector<int> CharacterAppearanceTomlReader::readInts(const std::string& path) const {
    const std::size_t count = doc_.arraySize(path);
    std::vector<int> values;
    values.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        values.push_back(doc_.getInt(path_.index(path, i)));
    }
    return values;
}

std::vector<SheetRegion> CharacterAppearanceTomlReader::readAppearanceRegions(
        const std::string& path) const {
    const std::vector<int> values = readInts(path);
    if (values.empty() || values.size() % 4 != 0) {
        throw ConfigError(Kind::InvalidValue, path);
    }
    std::vector<SheetRegion> regions;
    for (std::size_t i = 0; i < values.size(); i += 4) {
        const int col = values[i];
        const int row = values[i + 1];
        const int cols = values[i + 2];
        const int rows = values[i + 3];
        path_.requireNonNegative(col, path);
        path_.requireNonNegative(row, path);
        path_.requirePositive(cols, path);
        path_.requirePositive(rows, path);
        regions.push_back(SheetRegion(SheetCell(col, row), cols, rows));
    }
    return regions;
}

AppearanceOption CharacterAppearanceTomlReader::readAppearanceOption(
        const std::string& optionPath) const {
    AppearanceOption option;
    for (std::size_t i = 0; i < kCharacterAppearanceSideKeys.size(); ++i) {
        const std::string sidePath = path_.join(optionPath, kCharacterAppearanceSideKeys[i]);
        if (doc_.hasKey(sidePath)) {
            option.sides[i] = readAppearanceRegions(sidePath);
        }
    }
    return option;
}

AppearanceLayerData CharacterAppearanceTomlReader::readAppearanceLayer(
        const std::string& base) const {
    AppearanceLayerData layer;

    const std::string sheetPath = path_.join(base, kCharacterSheet);
    layer.sheetImage = doc_.getString(sheetPath);
    if (layer.sheetImage.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string gridPath = path_.join(base, kCharacterGrid);
    const std::array<int, 2> grid = doc_.getIntArray<2>(gridPath);
    path_.requirePositive(grid[0], gridPath);
    path_.requirePositive(grid[1], gridPath);
    layer.cellWidth = grid[0];
    layer.cellHeight = grid[1];

    const std::string offsetPath = path_.join(base, kCharacterOffset);
    if (doc_.hasKey(offsetPath)) {
        // Con signo: las capas ancladas a la coronilla se posicionan
        // sobre ella (offset.y negativo = sobre la cabeza).
        const std::array<int, 2> offset = doc_.getIntArray<2>(offsetPath);
        for (std::array<int, 2>& face: layer.offset) {
            face = offset;
        }
    }
    // Override por cara (opcional): `offset_front/side/back` ajustan una
    // dirección concreta sobre el offset base.
    for (std::size_t face = 0; face < kCharacterAppearanceSideKeys.size(); ++face) {
        const std::string path = path_.join(
                base, std::string(kCharacterOffset) + "_" + kCharacterAppearanceSideKeys[face]);
        if (doc_.hasKey(path)) {
            layer.offset[face] = doc_.getIntArray<2>(path);
        }
    }

    // Ancla de dibujo del offset: `body` (por defecto) o `head`.
    const std::string anchorPath = path_.join(base, kCharacterAnchor);
    if (doc_.hasKey(anchorPath)) {
        const std::string value = doc_.getString(anchorPath);
        bool found = false;
        for (std::size_t i = 0; i < kCharacterAppearanceAnchorKeys.size(); ++i) {
            if (value == kCharacterAppearanceAnchorKeys[i]) {
                layer.anchor = static_cast<AppearanceAnchor>(i);
                found = true;
                break;
            }
        }
        if (!found) {
            throw ConfigError(Kind::InvalidValue, anchorPath);
        }
    }

    const std::string optionsPath = path_.join(base, kCharacterOption);
    if (!doc_.hasKey(optionsPath)) {
        throw ConfigError(Kind::MissingStructure, optionsPath);
    }
    const std::size_t count = doc_.arraySize(optionsPath);
    if (count == 0) {
        throw ConfigError(Kind::InvalidValue, optionsPath);
    }
    for (std::size_t i = 0; i < count; ++i) {
        layer.options.push_back(readAppearanceOption(path_.index(optionsPath, i)));
    }
    return layer;
}

SkinAppearanceData CharacterAppearanceTomlReader::readSkinAppearance(
        const std::string& base) const {
    SkinAppearanceData skin;

    const std::string sheetPath = path_.join(base, kCharacterSheet);
    skin.paletteSheet = doc_.getString(sheetPath);
    if (skin.paletteSheet.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string gridPath = path_.join(base, kCharacterGrid);
    const std::array<int, 2> grid = doc_.getIntArray<2>(gridPath);
    path_.requirePositive(grid[0], gridPath);
    path_.requirePositive(grid[1], gridPath);
    skin.cellWidth = grid[0];
    skin.cellHeight = grid[1];

    const std::string countPath = path_.join(base, kCharacterCount);
    skin.count = doc_.getInt(countPath);
    path_.requirePositive(skin.count, countPath);
    return skin;
}

AppearanceData CharacterAppearanceTomlReader::read(const std::string& base) const {
    AppearanceData appearance;
    if (!doc_.hasKey(base)) {
        return appearance;
    }
    appearance.present = true;
    appearance.skin = readSkinAppearance(path_.join(base, kCharacterSkin));
    appearance.hair = readAppearanceLayer(path_.join(base, kCharacterHair));
    appearance.shirt = readAppearanceLayer(path_.join(base, kCharacterShirt));
    appearance.pants = readAppearanceLayer(path_.join(base, kCharacterPants));
    appearance.accessory = readAppearanceLayer(path_.join(base, kCharacterAccessory));
    return appearance;
}

}  // namespace world
