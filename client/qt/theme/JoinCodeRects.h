#pragma once

namespace JoinCodeRects {

// Velo negro sobre el paisaje del titulo: 1 - 184/255 ~= 0.28 deja el cielo
// y las nubes al mismo brillo que la referencia (ui/Join screen.png).
constexpr int kBackdropDimAlpha = 184;

// Pergamino (:/ui/join/scroll.png, 25x18): rollo izquierdo 12px, columna
// central estirable de 1px, rollo derecho 12px. Se ensambla a ancho logico
// y se escala x2.
constexpr int kScrollPieceW = 12;
constexpr int kScrollPieceH = 18;
constexpr int kScrollMidX = 12;
constexpr int kScrollRightX = 13;
constexpr int kScrollLogicalW = 168;

// Posicion del pergamino y hueco hasta la fila de ingreso (1280x720).
constexpr int kScrollTopY = 294;
constexpr int kScrollRowGap = 22;

// Marco de la caja de texto (:/ui/join/input_box.png, 18x18, Marco A):
// 9-slice con borde de 6px ensamblado a tamano logico y escalado x2.
constexpr int kInputSlice = 6;
constexpr int kInputLogicalW = 139;
constexpr int kInputLogicalH = 24;
constexpr int kInputScale = 2;

// Margenes internos del texto dentro de la caja (px logicos).
constexpr int kInputPadLeft = 14;
constexpr int kInputPadTop = 8;
constexpr int kInputPadRight = 14;
constexpr int kInputPadBottom = 8;

// Boton OK (:/ui/join/ok.png: 16x16 logico guardado a x4 = 64x64).
// En pantalla va a 32x32 (16 x2): NO atender al asset de x4.
constexpr int kOkSize = 32;
constexpr int kHoverBright = 115;

// Margenes de la pantalla (1280x720) y huecos del formulario.
constexpr int kMarginLeft = 96;
constexpr int kMarginTop = 64;
constexpr int kMarginRight = 28;
constexpr int kMarginBottom = 12;
constexpr int kCentralRightMargin = 68;
constexpr int kInputOkGap = 4;

}  // namespace JoinCodeRects
