#pragma once

#include <set>
#include <string>
#include <vector>

#include "world/AmbienceCatalog.h"

namespace tomlcfg {
class TomlDocument;
}

namespace world {

class AmbienceConfigLoader {
public:
    AmbienceCatalog loadFromFile(const std::string& path) const;

private:
    AmbienceCatalog read(const tomlcfg::TomlDocument& doc) const;

    std::vector<AmbiencePeriod> readPeriods(const tomlcfg::TomlDocument& doc) const;
    std::vector<Ambience> readAmbiences(const tomlcfg::TomlDocument& doc,
                                        const std::set<std::string>& periodIds) const;
    std::vector<AmbienceOverlay> readOverlays(const tomlcfg::TomlDocument& doc) const;

    Ambience readAmbience(const tomlcfg::TomlDocument& entry, const std::string& id,
                          const std::set<std::string>& periodIds) const;

    std::string readId(const tomlcfg::TomlDocument& entry, const std::string& table,
                       std::set<std::string>& seen) const;
    HourWindow readWindow(const tomlcfg::TomlDocument& entry, const std::string& path) const;

    void requireNoOverlap(const std::vector<AmbiencePeriod>& periods) const;
    void requireUniqueMaps(const std::vector<Ambience>& ambiences) const;

    std::string join(const std::string& left, const std::string& right) const;
};

}  // namespace world
