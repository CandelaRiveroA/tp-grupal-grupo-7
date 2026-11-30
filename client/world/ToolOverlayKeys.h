#pragma once

#include <array>

namespace world {

// Claves de tools_overlay.toml (ToolOverlayTomlReader).
constexpr const char* kToolOffset = "offset";
constexpr const char* kToolSheet = "sheet";
constexpr const char* kToolCell = "cell";
constexpr const char* kToolFrameTicks = "frame_ticks";
constexpr const char* kToolAction = "action";
constexpr const char* kToolFrames = "frames";
constexpr const char* kToolPivot = "pivot";
constexpr const char* kToolLayers = "layers";
constexpr const char* kToolAnchor = "anchor";
constexpr const char* kToolOffsetX = "offset_x";
constexpr const char* kToolOffsetYFrame = "offset_y";
constexpr const char* kToolAngle = "angle";
constexpr const char* kToolFlip = "flip";
constexpr const char* kToolScale = "scale";
constexpr const char* kToolCellSpan = "cell_span";
constexpr const char* kToolDrawn = "drawn";
constexpr const char* kToolBehind = "behind";
constexpr const char* kToolHeld = "held";
constexpr const char* kToolEffect = "effect";
constexpr const char* kToolAnchorTop = "top";
constexpr const char* kToolAnchorBody = "body";
constexpr const char* kToolAnchorBottom = "bottom";
// Direcciones en el mismo orden que world::Direction:
// Front=0, Back=1, Left=2, Right=3.
constexpr std::array<const char*, 4> kToolDirectionKeys = {
	"front", "back", "left", "right"};

}  // namespace world
