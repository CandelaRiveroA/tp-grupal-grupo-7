#include "world_model/FieldReader.h"

#include <array>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "world_model/Constants.h"
#include "world_model/FormatError.h"

namespace worldmodel {

FieldReader::FieldReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

int FieldReader::readFormatVersion() const {
    const int version = doc_.getInt("format_version");
    if (version != kFormatVersion) {
        throw FormatError(FormatErrorKind::InvalidValue, "format_version");
    }
    return version;
}

std::string FieldReader::join(const std::string& base, const std::string& key) const {
    return base + "." + key;
}

std::string FieldReader::idx(const std::string& base, std::size_t index) const {
    return base + "[" + std::to_string(index) + "]";
}

int FieldReader::readPositiveInt(const std::string& path) const {
    const int value = doc_.getInt(path);
    if (value <= 0) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    return value;
}

std::pair<int, int> FieldReader::readPositiveSize(const std::string& path) const {
    const std::array<int, 2> size = doc_.getIntArray<2>(path);
    if (size[0] <= 0 || size[1] <= 0) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    return {size[0], size[1]};
}

std::size_t FieldReader::checkedCellCount(int width, int height, const std::string& path) const {
    if (width <= 0 || height <= 0) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    const std::size_t cols = static_cast<std::size_t>(width);
    const std::size_t rows = static_cast<std::size_t>(height);
    if (cols > std::numeric_limits<std::size_t>::max() / rows) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    return cols * rows;
}

TilePos FieldReader::readTilePos(const std::string& path) const {
    const std::array<int, 2> values = doc_.getIntArray<2>(path);
    return TilePos{values[0], values[1]};
}

std::map<std::string, TilesetDef> FieldReader::readTilesets(const std::string& path) const {
    std::map<std::string, TilesetDef> tilesets;
    for (const std::string& name: doc_.subtableKeys(path)) {
        const std::string tilesetPath = join(path, name);
        const auto [cellWidth, cellHeight] = readPositiveSize(join(tilesetPath, "cell"));
        tilesets.emplace(name, TilesetDef{doc_.getString(join(tilesetPath, "image")), cellWidth,
                                          cellHeight});
    }
    return tilesets;
}

std::vector<bool> FieldReader::readBoolGrid(const std::string& path, int width, int height) const {
    const std::size_t cells = checkedCellCount(width, height, path);
    std::vector<bool> values = doc_.getBoolArray(path);
    if (values.size() != cells) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    return values;
}

TileGrid FieldReader::readGrid(const std::string& path, int width, int height,
                               const std::map<std::string, TilesetDef>& tilesets) const {
    const std::vector<std::string> texts = doc_.getStringArray(path);
    const std::size_t cells = checkedCellCount(width, height, path);
    if (texts.size() != cells) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }

    TileGrid grid;
    grid.reserve(cells);
    for (std::size_t i = 0; i < texts.size(); ++i) {
        const std::string cellPath = idx(path, i);
        const std::optional<TileRef> tile = codec_.decode(texts[i], cellPath);
        if (tile.has_value()) {
            checkTileset(tilesets, *tile, cellPath);
        }
        grid.push_back(tile);
    }
    return grid;
}

TileGrid FieldReader::readOptionalGrid(const std::string& path, int width, int height,
                                       const std::map<std::string, TilesetDef>& tilesets) const {
    if (doc_.hasKey(path)) {
        return readGrid(path, width, height, tilesets);
    }
    TileGrid grid;
    grid.assign(checkedCellCount(width, height, path), std::nullopt);
    return grid;
}

TileRef FieldReader::readTileRef(const std::string& path,
                                 const std::map<std::string, TilesetDef>& tilesets) const {
    const std::optional<TileRef> tile = codec_.decode(doc_.getString(path), path);
    if (!tile.has_value()) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
    checkTileset(tilesets, *tile, path);
    return *tile;
}

void FieldReader::checkTileset(const std::map<std::string, TilesetDef>& tilesets,
                               const TileRef& tile, const std::string& path) const {
    if (tilesets.find(tile.tileset) == tilesets.end()) {
        throw FormatError(FormatErrorKind::InvalidValue, path);
    }
}

}  // namespace worldmodel
