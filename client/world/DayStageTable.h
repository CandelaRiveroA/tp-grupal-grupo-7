#pragma once

#include <vector>

#include "world/SceneDescription.h"

namespace world {

// Una etapa del día tal como la declara ui/lighting.toml: desde qué hora
// rige, cuánta noche se ve (0.0 día pleno a 1.0 noche plena) y con qué arte
// (`when` day o night) se dibuja el mapa.
struct DayStage {
    TimeOfDay stage;
    int fromHour;
    double nightFactor;
    TimeOfDay look;
};

// Todas las etapas, ordenadas por hora. Solo datos: las usa game::DayPhase.
struct DayStageTable {
    std::vector<DayStage> stages;
};

}  // namespace world
