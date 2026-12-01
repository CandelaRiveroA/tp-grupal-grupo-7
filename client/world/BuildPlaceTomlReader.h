#pragma once

#include <array>
#include <string>

#include "toml/TomlDocument.h"
#include "world/BuildPlaceCatalog.h"
#include "world/TomlPath.h"

namespace world {

class BuildPlaceTomlReader {
public:
    explicit BuildPlaceTomlReader(const tomlcfg::TomlDocument& doc);

    BuildPlaceCatalog read() const;

private:
    const BuildPlaceState* stateFor(const std::string& name) const;

    BuildPlaceVisual readVisual(const std::string& sheet, int cellWidth, int cellHeight,
                                const std::string& base) const;

    const tomlcfg::TomlDocument& doc_;

    struct StateBinding {
        BuildPlaceState state;
        const char* tableKey;
    };

    std::array<StateBinding, 2> stateBindings_;

    TomlPath path_;
};

}  // namespace world
