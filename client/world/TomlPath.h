#pragma once

#include <cstddef>
#include <string>

namespace world {

// Arma los paths de clave de los readers TOML ("a.b", "a[3]") y valida los
// enteros que leen con el path completo en el ConfigError. UNA sola
// implementación para todos los readers (convención §9).
class TomlPath {
public:
    // "base.key".
    std::string join(const std::string& base, const std::string& key) const;

    // "base[i]" (elemento de un array).
    std::string index(const std::string& base, std::size_t i) const;

    // ConfigError(InvalidValue, path) si el valor no es > 0 / >= 0.
    void requirePositive(int value, const std::string& path) const;
    void requireNonNegative(int value, const std::string& path) const;
};

}  // namespace world
