#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "toml/TomlDocument.h"
#include "world/GroundCatalog.h"
#include "world/TomlPath.h"

namespace world {

class GroundTomlReader {
public:
    explicit GroundTomlReader(const tomlcfg::TomlDocument& doc);

    GroundCatalog read() const;

private:
    const GroundConsequence* consequenceFor(const std::string& name) const;

    const std::uint8_t* maskFor(const std::string& role) const;

    SpriteVisual readSprite(const std::string& sheet, int cellWidth, int cellHeight,
                            const std::string& cellPath) const;

    void readSpriteExtras(const std::string& base, SpriteVisual& sprite) const;

    void readPieces(const std::string& tilesPath, const std::string& sheet, int cellWidth,
                    int cellHeight, GroundVisual& visual) const;

    const tomlcfg::TomlDocument& doc_;

    struct GroundBinding {
        GroundConsequence consequence;
        const char* tableKey;
    };

    struct PieceBinding {
        const char* role;
        std::uint8_t mask;
    };

    std::array<GroundBinding, 3> groundBindings_;

    std::array<PieceBinding, 16> pieceBindings_;

    TomlPath path_;
};

}  // namespace world
