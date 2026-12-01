#pragma once

#include <string>
#include <vector>

#include "world/Color.h"
#include "world/PagedModal.h"
#include "world/WorldConstants.h"

namespace world {

struct WorldMapExteriorConfig {
    std::string id;
    std::string title;
};

struct WorldMapPinLabelConfig {
    std::string font = kDefaultFontFace;
    int fontSize = 0;
    bool bold = false;
    int gap = 0;
    int height = 0;
    int padX = 0;
};

// Configuración de presentación del mapa del mundo cargada desde el TOML.
// Reutiliza PagedModalSpec para el contenedor, flechas y colores base.
struct WorldMapConfig {
    explicit WorldMapConfig(const std::string& path);

    PagedModalSpec modal;
    int titleTopPad = 0;
    int titleHeight = 0;
    int titleFontSize = 0;
    int mapTopGap = 0;
    int mapBorder = 0;
    std::string unavailableText;
    int unavailableFontSize = 0;
    int pinSize = 0;
    int pinBorder = 0;
    WorldMapPinLabelConfig pinLabel;
    Color localRingColor{};
    std::vector<WorldMapExteriorConfig> exteriors;
};

}  // namespace world
