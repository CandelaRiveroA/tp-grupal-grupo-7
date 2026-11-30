#pragma once

#include "qt/theme/CharacterSheetRects.h"
#include "qt/theme/LobbyConstants.h"
#include "qt_theme/TitleSpriteRects.h"

namespace SaveListRects {

// Ventana exterior de madera (join_input_box.png a x2). Aloja exactamente
// 4 ranuras de partida sin separacion extra.
constexpr int kWindowScale = 2;
constexpr int kWindowSlice = 6;
constexpr int kWindowLogicalW = 416;
constexpr int kWindowLogicalH = 248;
constexpr int kWindowW = kWindowLogicalW * kWindowScale;
constexpr int kWindowH = kWindowLogicalH * kWindowScale;
constexpr int kWindowPad = 12;

// Ranura de partida (char_recessed_box.png a x2).
constexpr int kRowScale = 2;
constexpr int kRowSlice = 5;
constexpr int kRowLogicalW = 404;
constexpr int kRowLogicalH = 59;
constexpr int kRowW = kRowLogicalW * kRowScale;
constexpr int kRowH = kRowLogicalH * kRowScale;
constexpr int kVisibleRows = 4;

// Flechas de scroll (ui/save/arrow_{up,down}.png a x2), pegadas al borde
// derecho del panel.
constexpr int kScrollArrowW = 22;
constexpr int kScrollArrowH = 24;
constexpr int kScrollArrowGapTop = 12;
constexpr int kScrollArrowGapBottom = 16;

// Iconos de la ranura (ui/save/{coin,clock,delete}.png a x2).
constexpr int kCoinW = 18;
constexpr int kCoinH = 18;
constexpr int kClockW = 18;
constexpr int kClockH = 30;

// Badge "Cooperativa" (placa de madera): el PNG de 320x86 se reduce a la mitad.
constexpr int kCoopBadgeW = 160;
constexpr int kCoopBadgeH = 43;

constexpr int kDeleteSize = 24;

// Layout raiz: panel centrado en la ventana y "Volver" abajo a la derecha
// (margenes de LobbyConstants); los stretch salen de esa geometria.
constexpr int kWindowX = (TITLE_SCREEN_W - kWindowW) / 2;
constexpr int kWindowY = (TITLE_SCREEN_H - kWindowH) / 2;

// Separacion entre el panel y las flechas, y alto del sprite de "Volver",
// que TitleSprites escala x2.
constexpr int kArrowsGap = 12;
constexpr int kBackScale = 2;
constexpr int kBackH = ATLAS_BACK_H * kBackScale;

// Factores de stretch que dejan el panel en (kWindowX, kWindowY).
constexpr int kStretchTop = kWindowY - LobbyConstants::kScreenMarginTop;
constexpr int kStretchLeft = kWindowX - LobbyConstants::kScreenMarginLeft;
constexpr int kStretchRight = TITLE_SCREEN_W - LobbyConstants::kScreenMarginLeft -
                              LobbyConstants::kScreenMarginRight - kStretchLeft - kWindowW -
                              kArrowsGap - kScrollArrowW;
constexpr int kStretchBottom =
        TITLE_SCREEN_H - kWindowY - kWindowH - kBackH - LobbyConstants::kScreenMarginBottom;

static_assert(kStretchTop > 0 && kStretchLeft > 0 && kStretchRight > 0 && kStretchBottom > 0,
              "el panel de partidas no entra en la ventana del lobby");

// Tinte del hover (porcentajes): el relleno crema se multiplica hacia el trigo
// (224,180,81); los pixeles con promedio RGB menor a kHoverKeepMax (bordes) no cambian.
constexpr int kHoverTintR = 98;
constexpr int kHoverTintG = 92;
constexpr int kHoverTintB = 65;
constexpr int kHoverKeepMax = 100;
constexpr int kHoverBright = 115;

// Interior de la ranura (SaveRowButton): margenes y separaciones.
constexpr int kRowMarginLeft = 18;
constexpr int kRowMarginTop = 10;
constexpr int kRowMarginRight = 14;
constexpr int kRowMarginBottom = 10;
constexpr int kRowSpacing = 8;    // entre indice, retrato y columnas
constexpr int kRowTextGap = 4;    // entre lineas de una misma columna
constexpr int kRowIconGap = 4;    // entre un icono (moneda, reloj) y su texto
constexpr int kRowStatsGap = 16;  // entre el oro y el tiempo jugado

// Retrato de la ranura: el lienzo del catalogo a x2 (64x96).
constexpr int kPortraitScale = 2;
constexpr int kPortraitW = CharacterSheetRects::kCanvasW * kPortraitScale;
constexpr int kPortraitH = CharacterSheetRects::kCanvasH * kPortraitScale;

}  // namespace SaveListRects
