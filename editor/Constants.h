#pragma once

#include <QList>
#include <QMargins>
#include <QRect>
#include <QSize>
#include <string>

// Constantes del editor, agrupadas por archivo que las usa.
// Sin inline: por ser const, cada unidad de traduccion que las usa se queda
// con su propia copia (linkage interno).
namespace editor {

// WorkspaceView.cpp / MapTreeWidget.cpp
// Mapa que se muestra al abrir un mundo.
const std::string kHomeMapId = "farm";
// Ancho inicial de los paneles del cuerpo: arbol, lienzo y paleta.
const QList<int> kBodySplitterSizes{220, 600, 240};
const QSize kValidationDialogSize{480, 320};
constexpr int kHeadingIndent = 4;
constexpr int kTopBarSpacing = 8;
const QMargins kTopBarMargins{8, 4, 8, 4};
constexpr int kToolIconSize = 32;   // iconos de editor/resources/ui a tamano nativo

// MapTreeWidget.cpp
// Ancho minimo del boton de alta, para que no se corte su texto.
constexpr int kAddMapButtonMinWidth = 130;

// PaletteListWidget.cpp / PaletteView.cpp / PortalsView.cpp
// Margen interno del panel y de cada grupo de la paleta.
const QMargins kPaletteMargins{4, 4, 4, 4};
constexpr int kPaletteIconSize = 96;
constexpr int kPaletteCellWidth = 148;
constexpr int kPaletteMinCellHeight = 164;
// Presupuesto para border-image del item (hasta 8px por lado en :selected) y padding interno.
constexpr int kPaletteTextInset = 24;
constexpr int kPaletteCellPadding = 34;
constexpr int kPaletteItemSpacing = 6;

// MapCanvasView.cpp / MapLayerItem.cpp
constexpr double kMinZoom = 0.25;
constexpr double kMaxZoom = 8.0;
constexpr double kZoomStep = 1.25;
constexpr double kGhostOpacity = 0.65;
constexpr int kPortalClickThresholdPx = 3;
constexpr int kPortalPreviewCellPx = 32;

// TilesetCache.cpp
constexpr int kDefaultCellSize = 16;
constexpr int kFallbackSquareSize = 8;

// MarkerSprites.cpp / MapLayerItem.cpp / PortalsView.cpp
constexpr const char* kPortalSpritePath = ":/editor/markers/portal_rune.png";
constexpr const char* kPortalArrivalSpritePath =
	":/editor/markers/portal_arrival.png";
constexpr const char* kDefaultMarkerSpritePath =
	":/editor/markers/spawn_marker.png";
constexpr const char* kBedMarkerSpritePath = ":/editor/markers/bed_marker.png";
constexpr const char* kWindowsMarkersSpritePath =
	":/editor/markers/windows_markers_3.png";
const QRect kGeneralWindowSpriteRect{0, 0, kDefaultCellSize,
				     2 * kDefaultCellSize};
const QRect kCoopWindowSpriteRect{2 * kDefaultCellSize, 0, kDefaultCellSize,
				  kDefaultCellSize};
const QRect kSmallWindowSpriteRect{4 * kDefaultCellSize, 0, kDefaultCellSize,
			       2 * kDefaultCellSize};

// Ruta a los assets del cliente (tilesets de los escenarios).
const std::string kAssetsDir = TALLER_ASSETS_DIR;

// Catalogo de prefabs generados para la paleta del editor.
const std::string kPrefabsTomlPath = TALLER_PREFABS_TOML;

// MinimapGenerator.cpp
constexpr int kMinimapPxPerCell = 8;

// NineSliceFrame / WelcomeView
const QMargins kWindowSlice{6, 6, 6, 6};   // join_input_box.png 18x18
constexpr int kWindowScale = 2;            // igual que SAVE_WINDOW_SCALE del lobby
constexpr int kBaseFontPx = 16;            // Pixel Operator para todo el editor
constexpr int kWelcomePanelMinWidth = 460;
constexpr int kWelcomePanelMaxWidth = 560;
constexpr int kWelcomePanelMaxHeight = 280;
const QMargins kWelcomePanelPadding{4, 4, 4, 4};
const QMargins kWelcomeMargins{24, 12, 24, 14};
constexpr int kWelcomeSpacing = 10;
constexpr float kMsPerSecond = 1000.0f;

}  // namespace editor
