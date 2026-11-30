#pragma once

namespace CharacterRects {

// Pantalla de personaje. Ventana de madera (join_input_box.png a x2):
// ancho = retrato + hueco + formulario + 2 rellenos.
constexpr int kWindowScale = 2;
constexpr int kWindowSlice = 6;
constexpr int kWindowLogicalW = 278;
constexpr int kWindowLogicalH = 280;
constexpr int kWindowW = kWindowLogicalW * kWindowScale;
constexpr int kWindowH = kWindowLogicalH * kWindowScale;
constexpr int kWindowPad = 24;
constexpr int kWindowPadBottom = kWindowPad - 4;
constexpr int kPreviewColW = 216;
constexpr int kColumnGap = 31;
constexpr int kFormColW = 261;

// Espaciados del layout de la pantalla.
constexpr int kRootSpacing = 8;           // entre ventana, estado y "Volver"
constexpr int kWindowSpacing = 16;        // entre las columnas y el botón OK
constexpr int kFormSpacing = 12;          // entre filas del formulario
constexpr int kWorldInfoSpacing = 4;      // entre nombre del mundo y jugadores
constexpr int kSlidersGap = 8;            // del info del mundo a los sliders
constexpr int kSliderColumnSpacing = 12;  // entre sliders

// Retrato: canvas 32x48 del catalogo a x4.
constexpr int kPreviewW = 128;
constexpr int kPreviewH = 192;

constexpr int kArrowW = 24;
constexpr int kArrowH = 22;

constexpr int kOkSize = 32;
constexpr int kHoverBright = 112;

// textBox de Stardew bajado a 48x12 y ampliado x3; los margenes incluyen la
// sombra (izquierda y abajo), por eso no son simetricos.
constexpr int kInputSourceDiv = 4;
constexpr int kInputMarginLeft = 3;
constexpr int kInputMarginTop = 2;
constexpr int kInputMarginRight = 2;
constexpr int kInputMarginBottom = 2;
constexpr int kInputLogicalW = 87;
constexpr int kInputLogicalH = 12;
constexpr int kInputScale = 3;

// Maximo de caracteres de las cajas; pasado el ancho util el campo hace scroll.
constexpr int kInputMaxChars = 24;

constexpr int kInputPadLeft = 10;
constexpr int kInputPadTop = 6;
constexpr int kInputPadRight = 6;
constexpr int kInputPadBottom = 6;

constexpr int kInputLabelGap = 4;

// Hueco uniforme entre el retrato y las filas de apariencia.
constexpr int kRowGap = 4;

// Espaciados internos de CycleRow y SliderRow.
constexpr int kCycleLineSpacing = 8;
constexpr int kCycleBlockSpacing = 0;
constexpr int kSliderBlockSpacing = 2;
constexpr int kSliderLineSpacing = 12;
constexpr int kSliderValueMinWidth = 24;

}  // namespace CharacterRects
