#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace world {

class MapIdSet {
public:
    MapIdSet() = default;
    MapIdSet(std::vector<std::string> ids, std::vector<std::string> prefixes);

    bool contains(const std::string& mapId) const;

    std::optional<std::size_t> matchLength(const std::string& mapId) const;

    bool empty() const;

    const std::vector<std::string>& ids() const;
    const std::vector<std::string>& prefixes() const;

private:
    bool startsWith(const std::string& text, const std::string& prefix) const;

    std::vector<std::string> ids_;
    std::vector<std::string> prefixes_;
};

}  // namespace world
