#pragma once

#include <map>
#include <optional>
#include <string>
#include <utility>

#include "game/AmbienceOutput.h"
#include "world/AmbienceCatalog.h"

namespace game {

class AmbienceDirector {
public:
    AmbienceDirector(const world::AmbienceCatalog& catalog, AmbienceOutput& output);

    void update(const std::string& mapId, int hour);

    void stop();

    // Silencia solo la música de fondo (los overlays siguen). Al des-silenciar
    // vuelve la pista que corresponde al mapa y la hora actuales.
    void silenceMusic(bool silenced);

private:
    void applyTrack(const std::string& mapId, int hour);
    void applyOverlays(int hour);

    const world::AmbienceCatalog& catalog_;
    AmbienceOutput& output_;
    std::optional<std::pair<std::string, int>> applied_;
    std::string track_;
    bool musicSilenced_;
    std::map<std::string, std::string> overlays_;
};

}  // namespace game
