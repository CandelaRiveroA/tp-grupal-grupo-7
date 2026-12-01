#pragma once

#include <array>
#include <cstdint>

namespace sdl {
namespace render {

// Constantes de presentación de la capa de render.
constexpr int kSpriteOverdrawMarginPixels = 128;
constexpr int kAxisCenterDivisor = 2;
constexpr int kScreenOrigin = 0;
constexpr double kFullSourceFraction = 1.0;

// Encuadre de la cámara. El mundo que entra en la ventana llena como mucho
// kCameraFitRatio del eje más restrictivo: deja aire y los NPCs no se ven
// gigantes. kCameraHudBandPixels es la banda inferior de la ventana que el
// mundo encuadrado deja libre (ahí vive el inventario). El zoom nunca baja
// de 1 (los mapas grandes scrollean) y el máximo es un tope de seguridad
// para mapas patológicamente chicos.
constexpr double kCameraFitRatio = 0.7;
constexpr int kCameraHudBandPixels = 94;
constexpr double kMinCameraZoom = 1.0;
constexpr double kMaxCameraZoom = 2.5;

// Separación del cartel de obtenido respecto del borde izquierdo de la
// ventana (px).
constexpr int kObtainedBannerMarginX = 12;

// Colores testigo que trae el arte base de Stardew (PlayerAppearancePainter).
// El recolor de piel los cambia por la fila elegida de skinColors; las mangas
// se reemplazan por tres tonos muestreados de la camisa. Son datos del arte,
// no reglas que el jugador pueda cambiar.
constexpr int kSkinTones = 3;
constexpr std::array<std::array<std::uint8_t, 3>, 3> kSleeveMarkers = {{
        {{74, 12, 6}},
        {{112, 23, 24}},
        {{142, 31, 12}},
}};
constexpr int kSleeveSampleX = 0;
// Tonos de la manga muestreados de la camisa, en el orden de los testigos:
// oscuro, medio y claro.
constexpr std::array<int, 3> kSleeveSampleY = {{0, 3, 1}};

}  // namespace render
}  // namespace sdl
