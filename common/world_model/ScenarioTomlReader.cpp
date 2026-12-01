#include "world_model/ScenarioTomlReader.h"

#include <optional>
#include <string>

#include "world_model/FormatError.h"

namespace worldmodel {

ScenarioTomlReader::ScenarioTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc), fields_(doc) {}

Scenario ScenarioTomlReader::read() const {
    fields_.readFormatVersion();

    Scenario scenario;
    scenario.tilesets = fields_.readTilesets("tilesets");

    scenario.id = doc_.getString(fields_.join("scenario", "id"));
    const std::string kindPath = fields_.join("scenario", "kind");
    const std::optional<MapKind> kind = vocabulary_.mapKindFrom(doc_.getString(kindPath));
    if (!kind.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, kindPath);
    }
    scenario.kind = *kind;

    scenario.width = fields_.readPositiveInt(fields_.join("scenario", "width"));
    scenario.height = fields_.readPositiveInt(fields_.join("scenario", "height"));
    scenario.tileSize = fields_.readPositiveInt(fields_.join("scenario", "tile_size"));

    scenario.collision = fields_.readBoolGrid(fields_.join("scenario", "collision"), scenario.width,
                                              scenario.height);
    scenario.ground = fields_.readGrid(fields_.join("scenario", "ground"), scenario.width,
                                       scenario.height, scenario.tilesets);
    scenario.front = fields_.readOptionalGrid(fields_.join("scenario", "front"), scenario.width,
                                              scenario.height, scenario.tilesets);
    return scenario;
}

}  // namespace worldmodel
