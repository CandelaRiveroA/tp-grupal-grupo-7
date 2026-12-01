#pragma once

// Medidas del PromptForm (pergamino + caja de texto + OK), compartido por
// las pantallas de usuario y de código de invitación.
namespace PromptRects {

// Pergamino (:/ui/join/scroll.png, 25x18): rollos de 12px y columna central de 1px
// que se estira; se ensambla a ancho logico y se escala x2.
constexpr int kScrollPieceW = 12;
constexpr int kScrollPieceH = 18;
constexpr int kScrollMidX = 12;
constexpr int kScrollRightX = 13;
constexpr int kScrollLogicalW = 168;

// Margenes del texto dentro del pergamino y hueco hasta la fila de ingreso.
constexpr int kBannerPadX = 8;
constexpr int kBannerPadY = 2;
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
constexpr int kInputOkGap = 4;

}  // namespace PromptRects
