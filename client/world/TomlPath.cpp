#include "world/TomlPath.h"

#include "world/ConfigError.h"

namespace world {

std::string TomlPath::join(const std::string& base, const std::string& key) const {
    return base + "." + key;
}

std::string TomlPath::index(const std::string& base, const std::size_t i) const {
    return base + "[" + std::to_string(i) + "]";
}

void TomlPath::requirePositive(const int value, const std::string& path) const {
    if (value <= 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, path);
    }
}

void TomlPath::requireNonNegative(const int value, const std::string& path) const {
    if (value < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, path);
    }
}

}  // namespace world
