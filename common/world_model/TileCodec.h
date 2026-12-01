#pragma once

#include <optional>
#include <string>

#include "world_model/Tile.h"

namespace worldmodel {

class TileCodec {
public:
    // "" -> nullopt; texto invalido -> FormatError(InvalidValue, path).
    std::optional<TileRef> decode(const std::string& text, const std::string& path) const;
    // nullopt -> ""; tile -> "tileset:column,row".
    std::string encode(const std::optional<TileRef>& tile) const;

private:
    bool parseInt(const std::string& text, int& value) const;
};

}  // namespace worldmodel
