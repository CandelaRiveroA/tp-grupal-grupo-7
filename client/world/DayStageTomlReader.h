#pragma once

#include <map>
#include <string>

#include "toml/TomlDocument.h"
#include "world/DayStageTable.h"

namespace world {

// Traduce los [[stage]] de ui/lighting.toml a una DayStageTable. Exige las
// cuatro etapas una vez cada una, horas distintas, la noche entre 0 y 1 y
// un arte day o night; si no, ConfigError con el path de la entrada.
class DayStageTomlReader {
public:
    explicit DayStageTomlReader(const tomlcfg::TomlDocument& doc);

    DayStageTable read() const;

private:
    const tomlcfg::TomlDocument& doc_;
    // Nombre de la etapa en el TOML -> etapa.
    std::map<std::string, TimeOfDay> stages_;
    // Arte que puede usar una etapa (solo existen day y night).
    std::map<std::string, TimeOfDay> looks_;
};

}  // namespace world
