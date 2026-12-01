#pragma once

// Medidas de la pantalla del código de invitación; las del formulario están
// en PromptRects y los márgenes derecho/inferior en LobbyConstants.
namespace JoinCodeRects {

// Velo negro sobre el paisaje del titulo: 1 - 184/255 ~= 0.28 deja el cielo
// y las nubes al mismo brillo que la referencia (ui/Join screen.png).
constexpr int kBackdropDimAlpha = 184;

// Posicion del pergamino (1280x720).
constexpr int kScrollTopY = 294;
constexpr int kStatusGap = 18;

// Margenes de la pantalla (1280x720).
constexpr int kMarginLeft = 96;
constexpr int kMarginTop = 64;
constexpr int kCentralRightMargin = 68;

}  // namespace JoinCodeRects
