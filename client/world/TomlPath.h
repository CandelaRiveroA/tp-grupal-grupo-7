#pragma once

#include <cstddef>
#include <string>

namespace world {

class TomlPath {
public:
    std::string join(const std::string& base, const std::string& key) const;

    std::string index(const std::string& base, std::size_t i) const;

    void requirePositive(int value, const std::string& path) const;
    void requireNonNegative(int value, const std::string& path) const;
};

}  // namespace world
