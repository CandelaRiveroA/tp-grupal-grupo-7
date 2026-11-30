#pragma once

namespace sdl {


constexpr const char* kNearestScaleQuality = "0";

// Prefijo de cada nivel de Logger.
constexpr const char* kLogInfoPrefix = "[SDL][INFO] ";
constexpr const char* kLogWarningPrefix = "[SDL][WARNING] ";
constexpr const char* kLogErrorPrefix = "[SDL][ERROR] ";

enum class Flip { None, Horizontal };

}  // namespace sdl
