#pragma once

namespace world {

// Claves de las etapas del día en ui/lighting.toml (DayStageTomlReader).
// Los nombres "day" y "night" son los mismos del `when` de las escenas
// (SceneKeys.h); las etapas intermedias de luz tienen nombre propio.
constexpr const char* kKeyStage = "stage";
constexpr const char* kKeyStageId = "id";
constexpr const char* kKeyStageFromHour = "from_hour";
constexpr const char* kKeyStageNightFactor = "night_factor";
constexpr const char* kKeyStageLook = "look";
constexpr const char* kStageDusk = "dusk";
constexpr const char* kStageEvening = "evening";

}  // namespace world
