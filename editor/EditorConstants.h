#pragma once

namespace editor {

constexpr const char* kAssetsDir = TALLER_ASSETS_DIR;
constexpr const char* kPrefabsTomlPath = TALLER_PREFABS_TOML;
constexpr const char* kUiConfigResourcePath = ":/editor/editor_ui.toml";

// Arranque de la aplicacion: estilo, fuentes registradas, fuente base y hoja de estilos.
constexpr const char* kAppStyle = "Fusion";
constexpr const char* kStardewFontResourcePath = ":/fonts/stardew.ttf";
constexpr const char* kPixelOperatorFontResourcePath = ":/fonts/pixel_operator.ttf";
constexpr const char* kFontFamily = "Pixel Operator";
constexpr int kBaseFontPx = 16;
constexpr const char* kStyleSheetResourcePath = ":/editor/editor.qss";

constexpr double kMinZoom = 0.25;
constexpr double kMaxZoom = 8.0;
constexpr double kZoomStep = 1.25;

// Celda por defecto y patron de la textura de reemplazo cuando falta una hoja de tileset.
constexpr int kDefaultCellSize = 16;
constexpr int kFallbackSquareSize = 8;
// Resolucion de salida de los minimapas exportados.
constexpr int kMinimapPxPerCell = 8;

}  // namespace editor
