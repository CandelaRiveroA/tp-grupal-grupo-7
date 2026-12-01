#include "world/AmbienceConfigLoader.h"

#include <utility>

#include "toml/TomlDocument.h"
#include "world/AudioKeys.h"
#include "world/ConfigError.h"
#include "world/MapIdSetReader.h"
#include "world/TomlKeys.h"

namespace world {

AmbienceCatalog AmbienceConfigLoader::loadFromFile(const std::string& path) const {
    try {
        const tomlcfg::TomlDocument doc(path, tomlcfg::TomlDocument::Source::File);
        return read(doc);
    } catch (const tomlcfg::TomlError& error) {
        throw ConfigError(error);
    }
}

AmbienceCatalog AmbienceConfigLoader::read(const tomlcfg::TomlDocument& doc) const {
    std::vector<AmbiencePeriod> periods = readPeriods(doc);
    std::set<std::string> periodIds;
    for (const AmbiencePeriod& period: periods) {
        periodIds.insert(period.id);
    }
    std::vector<Ambience> ambiences = readAmbiences(doc, periodIds);
    std::vector<AmbienceOverlay> overlays = readOverlays(doc);
    return AmbienceCatalog(std::move(periods), std::move(ambiences), std::move(overlays));
}

std::vector<AmbiencePeriod> AmbienceConfigLoader::readPeriods(
        const tomlcfg::TomlDocument& doc) const {
    std::vector<AmbiencePeriod> periods;
    for (const tomlcfg::TomlDocument& entry: doc.getTableArray(kKeyAmbiencePeriods)) {
        AmbiencePeriod period;
        period.id = entry.getString(kKeyAmbienceId);
        if (period.id.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue,
                              join(kKeyAmbiencePeriods, kKeyAmbienceId));
        }
        period.window = readWindow(entry, join(kKeyAmbiencePeriods, period.id));
        periods.push_back(period);
    }
    if (periods.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, kKeyAmbiencePeriods);
    }
    requireNoOverlap(periods);
    return periods;
}

std::vector<Ambience> AmbienceConfigLoader::readAmbiences(
        const tomlcfg::TomlDocument& doc, const std::set<std::string>& periodIds) const {
    std::vector<Ambience> ambiences;
    std::set<std::string> seen;
    for (const tomlcfg::TomlDocument& entry: doc.getTableArray(kKeyAmbiences)) {
        ambiences.push_back(readAmbience(entry, readId(entry, kKeyAmbiences, seen), periodIds));
    }
    requireUniqueMaps(ambiences);
    return ambiences;
}

Ambience AmbienceConfigLoader::readAmbience(const tomlcfg::TomlDocument& entry,
                                            const std::string& id,
                                            const std::set<std::string>& periodIds) const {
    Ambience ambience;
    ambience.id = id;
    const std::string path = join(kKeyAmbiences, id);
    ambience.maps = MapIdSetReader().read(entry, path);
    if (ambience.maps.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, join(path, kKeyMapIds));
    }
    if (entry.hasKey(kKeyAmbienceTracks)) {
        for (const std::string& key: entry.subtableKeys(kKeyAmbienceTracks)) {
            const std::string trackPath = join(kKeyAmbienceTracks, key);
            if (periodIds.count(key) == 0) {
                throw ConfigError(ConfigErrorKind::InvalidValue, join(path, trackPath));
            }
            ambience.tracks[key] = entry.getString(trackPath);
        }
    }
    if (entry.hasKey(kKeyAmbienceDefault)) {
        ambience.fallback = entry.getString(kKeyAmbienceDefault);
    }
    if (ambience.tracks.empty() && ambience.fallback.empty()) {
        throw ConfigError(ConfigErrorKind::MissingStructure, join(path, kKeyAmbienceTracks));
    }
    return ambience;
}

std::vector<AmbienceOverlay> AmbienceConfigLoader::readOverlays(
        const tomlcfg::TomlDocument& doc) const {
    std::vector<AmbienceOverlay> overlays;
    if (!doc.hasKey(kKeyAmbienceOverlays)) {
        return overlays;
    }
    std::set<std::string> seen;
    for (const tomlcfg::TomlDocument& entry: doc.getTableArray(kKeyAmbienceOverlays)) {
        AmbienceOverlay overlay;
        overlay.id = readId(entry, kKeyAmbienceOverlays, seen);
        const std::string path = join(kKeyAmbienceOverlays, overlay.id);
        overlay.file = entry.getString(kKeyAmbienceFile);
        if (overlay.file.empty()) {
            throw ConfigError(ConfigErrorKind::InvalidValue, join(path, kKeyAmbienceFile));
        }
        overlay.window = readWindow(entry, path);
        overlays.push_back(overlay);
    }
    return overlays;
}

std::string AmbienceConfigLoader::readId(const tomlcfg::TomlDocument& entry,
                                         const std::string& table,
                                         std::set<std::string>& seen) const {
    const std::string id = entry.getString(kKeyAmbienceId);
    if (id.empty() || !seen.insert(id).second) {
        throw ConfigError(ConfigErrorKind::InvalidValue, join(table, kKeyAmbienceId));
    }
    return id;
}

HourWindow AmbienceConfigLoader::readWindow(const tomlcfg::TomlDocument& entry,
                                            const std::string& path) const {
    const HourWindow window(entry.getInt(kKeyAmbienceFrom), entry.getInt(kKeyAmbienceTo));
    if (!window.valid()) {
        throw ConfigError(ConfigErrorKind::InvalidValue, path);
    }
    return window;
}

void AmbienceConfigLoader::requireNoOverlap(const std::vector<AmbiencePeriod>& periods) const {
    for (int hour = 0; hour < kHoursPerDay; ++hour) {
        int covering = 0;
        for (const AmbiencePeriod& period: periods) {
            covering += period.window.contains(hour) ? 1 : 0;
        }
        if (covering > 1) {
            throw ConfigError(ConfigErrorKind::InvalidValue, kKeyAmbiencePeriods);
        }
    }
}

void AmbienceConfigLoader::requireUniqueMaps(const std::vector<Ambience>& ambiences) const {
    std::set<std::string> ids;
    std::set<std::string> prefixes;
    for (const Ambience& ambience: ambiences) {
        const std::string path = join(kKeyAmbiences, ambience.id);
        for (const std::string& id: ambience.maps.ids()) {
            if (!ids.insert(id).second) {
                throw ConfigError(ConfigErrorKind::InvalidValue, join(path, kKeyMapIds));
            }
        }
        for (const std::string& prefix: ambience.maps.prefixes()) {
            if (!prefixes.insert(prefix).second) {
                throw ConfigError(ConfigErrorKind::InvalidValue, join(path, kKeyMapPrefixes));
            }
        }
    }
}

std::string AmbienceConfigLoader::join(const std::string& left, const std::string& right) const {
    return left + kPathSeparator + right;
}

}  // namespace world
