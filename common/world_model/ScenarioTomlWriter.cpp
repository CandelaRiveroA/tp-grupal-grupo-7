#include "world_model/ScenarioTomlWriter.h"

#include <sstream>
#include <string>

#include <toml++/toml.hpp>

#include "world_model/Constants.h"

namespace worldmodel {

std::string ScenarioTomlWriter::write(const Scenario& scenario) const {
    std::ostringstream stream;
    stream << "format_version = " << kFormatVersion << "\n\n[scenario]\n";

    toml::table scalars;
    scalars.insert("id", scenario.id);
    fields_.insertLayerScalars(scalars, vocabulary_.toText(scenario.kind), scenario.width,
                               scenario.height, scenario.tileSize);
    stream << scalars << '\n';

    fields_.appendBoolGrid(stream, "collision", scenario.collision, scenario.width);
    fields_.appendTileGrid(stream, "ground", scenario.ground, scenario.width);
    fields_.appendOptionalTileGrid(stream, "front", scenario.front, scenario.width);

    toml::table tilesetsRoot;
    tilesetsRoot.insert("tilesets", fields_.writeTilesets(scenario.tilesets));
    stream << '\n' << tilesetsRoot << '\n';
    return stream.str();
}

}  // namespace worldmodel
