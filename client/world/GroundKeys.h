#pragma once

namespace world {

// Claves de ground.toml (GroundTomlReader).
constexpr const char* kGroundSheetImage = "sheet.image";
constexpr const char* kGroundSheetCell = "sheet.cell";
constexpr const char* kGround = "ground";
constexpr const char* kGroundSprite = "sprite";
constexpr const char* kGroundTiles = "tiles";
// Hoja propia opcional de una consecuencia (con su tamaño de celda).
constexpr const char* kGroundImage = "image";
constexpr const char* kGroundCell = "cell";
// Opcionales del sprite de la consecuencia: bloque de celdas, tinte y
// tamaño en el mapa.
constexpr const char* kGroundBlock = "block";
constexpr const char* kGroundTint = "tint";
constexpr const char* kGroundDrawn = "drawn";

}  // namespace world
