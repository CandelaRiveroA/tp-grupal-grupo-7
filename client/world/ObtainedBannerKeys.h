#pragma once

namespace world {

// Claves de obtained_banner.toml (ObtainedBannerTomlReader).
constexpr const char* kBannerFrame = "frame";
constexpr const char* kBannerSheet = "sheet";
constexpr const char* kBannerCell = "cell";
constexpr const char* kBannerIcon = "icon";
constexpr const char* kBannerTopLeft = "top_left";
constexpr const char* kBannerTopRight = "top_right";
constexpr const char* kBannerBottomLeft = "bottom_left";
constexpr const char* kBannerBottomRight = "bottom_right";
constexpr const char* kBannerTop = "top";
constexpr const char* kBannerBottom = "bottom";
constexpr const char* kBannerLeft = "left";
constexpr const char* kBannerRight = "right";
constexpr const char* kBannerFill = "fill";
constexpr const char* kBannerSizeFactor = "size_factor";
constexpr const char* kBannerIconMargin = "icon_margin";
constexpr const char* kBannerIconOffsetX = "icon_offset_x";
constexpr const char* kBannerIconOffsetY = "icon_offset_y";
constexpr const char* kBannerDurationTicks = "duration_ticks";
constexpr const char* kBannerMaxVisible = "max_visible";
constexpr const char* kBannerStackGap = "stack_gap";
// Iconos del cartel: subtablas [icons.<contentId>]. Cualquier contenido
// del juego puede tener su icono (vocabulario genérico: el mismo del
// inventario y los ítems del piso).
constexpr const char* kBannerIcons = "icons";

}  // namespace world
