#include "world/CharacterPaletteLoader.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "world/ConfigError.h"
#include "world/PaletteKeys.h"

namespace world {

CharacterPalettes CharacterPaletteLoader::loadFromString(const std::string& toml) const {
    try {
        const tomlcfg::TomlDocument doc(toml, tomlcfg::TomlDocument::Source::Text);
        return read(doc);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

CharacterPalettes CharacterPaletteLoader::loadFromFile(const std::string& path) const {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        return read(doc);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

CharacterPalettes CharacterPaletteLoader::read(const tomlcfg::TomlDocument& doc) const {
    CharacterPalettes palettes;
    palettes.eyes = readColors(doc, kPaletteEyesTable);
    palettes.hair = readColors(doc, kPaletteHairTable);
    palettes.pants = readColors(doc, kPalettePantsTable);
    return palettes;
}

std::vector<std::array<int, 3>> CharacterPaletteLoader::readColors(const tomlcfg::TomlDocument& doc,
                                                                   const std::string& table) const {
    std::vector<std::array<int, 3>> colors;
    const std::vector<tomlcfg::TomlDocument> entries = doc.getTableArray(table);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const std::string path = table + "[" + std::to_string(i) + "]." + kPaletteColorKey;
        const std::array<int, 3> color = entries[i].getIntArray<3>(kPaletteColorKey);
        const bool invalid = std::any_of(color.begin(), color.end(), [](const int channel) {
            return channel < 0 || channel > kPaletteMaxChannel;
        });
        if (invalid) {
            throw ConfigError(ConfigErrorKind::InvalidValue, path);
        }
        colors.push_back(color);
    }
    return colors;
}

}  // namespace world
