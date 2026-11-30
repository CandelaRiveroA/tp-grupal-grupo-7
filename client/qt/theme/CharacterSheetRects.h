#pragma once

#include <QRgb>

namespace CharacterSheetRects {

// Medidas de las hojas de Stardew y del lienzo, en pixeles del arte. La pose
// (cuerpo y brazos) sale de characters.toml.
constexpr int kCanvasW = 32;
constexpr int kCanvasH = 48;
// Escala del sizeHint de CharacterPreview (pantalla de personaje).
constexpr int kPreviewHintScale = 6;
constexpr int kBodyX = 8;
// Sube el personaje para que los zapatos queden sobre la sombra del fondo.
constexpr int kBodyY = 9;

constexpr QRgb kPupilRgb = 0x682b0f;
constexpr QRgb kRgbMask = 0x00FFFFFF;
constexpr int kSkinWitnessCount = 3;

// Peinados: hoja recortada a las 24 celdas usadas (fila 0 completa + mitad de fila 1).
constexpr int kHairW = 16;
constexpr int kHairH = 32;
constexpr int kHairColumns = 16;
constexpr int kHairStrideY = 32;
constexpr int kHairCount = 24;
constexpr int kHairOffsetY = 0;

// Camisas: hoja recortada a las 48 celdas usadas (3 filas).
constexpr int kShirtSize = 8;
constexpr int kShirtColumns = 16;
constexpr int kShirtStrideY = 8;
constexpr int kShirtCount = 48;
constexpr int kShirtX = 4;
constexpr int kShirtY = 15;

// Los brazos de la hoja traen 3 colores marcador que la camisa reemplaza.
constexpr QRgb kSleeveDarkRgb = 0x4a0c06;
constexpr QRgb kSleeveMidRgb = 0x701718;
constexpr QRgb kSleeveLightRgb = 0x8e1f0c;
constexpr int kSleeveSampleX = 0;
constexpr int kSleeveDarkY = 0;
constexpr int kSleeveMidY = 3;
constexpr int kSleeveLightY = 1;

// Pantalones: hoja recortada a los 7 teñibles, en el orden del catalogo.
constexpr int kPantsW = 16;
constexpr int kPantsH = 32;
constexpr int kPantsStrideX = 16;
constexpr int kPantsCells = 7;
// Solo pantalones casi grises: el tinte multiplica y ensucia los de color propio.
constexpr int kPantsDyeablePercent = 70;
constexpr int kPantsGreySpread = 18;

// Accesorios: hoja recortada a las 19 celdas leidas. Indice 0 = ninguno. Con
// offset 2 el vello facial cae bajo los ojos.
constexpr int kAccSize = 16;
constexpr int kAccColumns = 8;
constexpr int kAccStrideY = 16;
constexpr int kAccCount = 20;
constexpr int kAccOffsetY = 2;

}  // namespace CharacterSheetRects
