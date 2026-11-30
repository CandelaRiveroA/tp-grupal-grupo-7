#pragma once

#include <map>
#include <string>
#include <vector>

#include "world/HourWindow.h"
#include "world/MapIdSet.h"

namespace world {

struct AmbiencePeriod {
    std::string id;
    HourWindow window;
};

struct Ambience {
    std::string id;
    MapIdSet maps;
    std::map<std::string, std::string> tracks;
    std::string fallback;
};

struct AmbienceOverlay {
    std::string id;
    std::string file;
    HourWindow window;
};

class AmbienceCatalog {
public:
    AmbienceCatalog(std::vector<AmbiencePeriod> periods, std::vector<Ambience> ambiences,
                    std::vector<AmbienceOverlay> overlays);

    std::string periodAt(int hour) const;

    std::string trackFor(const std::string& mapId, int hour) const;

    std::vector<AmbienceOverlay> overlaysAt(int hour) const;

    const std::vector<AmbiencePeriod>& periods() const;
    const std::vector<Ambience>& ambiences() const;
    const std::vector<AmbienceOverlay>& overlays() const;

private:
    const Ambience* ambienceFor(const std::string& mapId) const;

    std::vector<AmbiencePeriod> periods_;
    std::vector<Ambience> ambiences_;
    std::vector<AmbienceOverlay> overlays_;
};

}  // namespace world
