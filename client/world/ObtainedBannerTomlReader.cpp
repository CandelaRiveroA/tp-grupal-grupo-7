#include "world/ObtainedBannerTomlReader.h"

#include <array>

#include "world/ConfigError.h"
#include "world/ObtainedBannerKeys.h"

namespace world {

using tomlcfg::TomlDocument;
using Kind = ConfigErrorKind;

ObtainedBannerTomlReader::ObtainedBannerTomlReader(const TomlDocument& doc): doc_(doc) {}

std::string ObtainedBannerTomlReader::join(const std::string& base, const std::string& key) const {
    return base + "." + key;
}

SheetCell ObtainedBannerTomlReader::readCell(const std::string& base,
                                              const std::string& key) const {
    return SheetCell(doc_, join(base, key));
}

BannerFrame ObtainedBannerTomlReader::readFrame() const {
    BannerFrame frame;

    const std::string sheetPath = join(kBannerFrame, kBannerSheet);
    frame.sheetImage = doc_.getString(sheetPath);
    if (frame.sheetImage.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string cellPath = join(kBannerFrame, kBannerCell);
    const std::array<int, 2> cell = doc_.getIntArray<2>(cellPath);
    if (cell[0] <= 0 || cell[1] <= 0) {
        throw ConfigError(Kind::InvalidValue, cellPath);
    }
    frame.cellWidth = cell[0];
    frame.cellHeight = cell[1];

    frame.topLeft = readCell(kBannerFrame, kBannerTopLeft);
    frame.topRight = readCell(kBannerFrame, kBannerTopRight);
    frame.bottomLeft = readCell(kBannerFrame, kBannerBottomLeft);
    frame.bottomRight = readCell(kBannerFrame, kBannerBottomRight);
    frame.top = readCell(kBannerFrame, kBannerTop);
    frame.bottom = readCell(kBannerFrame, kBannerBottom);
    frame.left = readCell(kBannerFrame, kBannerLeft);
    frame.right = readCell(kBannerFrame, kBannerRight);
    frame.fill = readCell(kBannerFrame, kBannerFill);
    return frame;
}

SpriteVisual ObtainedBannerTomlReader::readIcon(const std::string& base) const {
    return SpriteVisual(doc_, base, kBannerIcon);
}

ObtainedBannerCatalog ObtainedBannerTomlReader::read() const {
    ObtainedBannerCatalog catalog;

    if (doc_.hasKey(kBannerFrame)) {
        catalog.frame = readFrame();
    }

    if (doc_.hasKey(kBannerSizeFactor)) {
        catalog.sizeFactor = doc_.getDouble(kBannerSizeFactor);
        if (catalog.sizeFactor <= 0.0) {
            throw ConfigError(Kind::InvalidValue, kBannerSizeFactor);
        }
    }
    if (doc_.hasKey(kBannerIconMargin)) {
        catalog.iconMargin = doc_.getInt(kBannerIconMargin);
        if (catalog.iconMargin < 0) {
            throw ConfigError(Kind::InvalidValue, kBannerIconMargin);
        }
    }
    // Los offsets pueden ser negativos (mueven en cualquier sentido).
    if (doc_.hasKey(kBannerIconOffsetX)) {
        catalog.iconOffsetX = doc_.getInt(kBannerIconOffsetX);
    }
    if (doc_.hasKey(kBannerIconOffsetY)) {
        catalog.iconOffsetY = doc_.getInt(kBannerIconOffsetY);
    }
    if (doc_.hasKey(kBannerDurationTicks)) {
        catalog.durationTicks = doc_.getInt(kBannerDurationTicks);
        if (catalog.durationTicks <= 0) {
            throw ConfigError(Kind::InvalidValue, kBannerDurationTicks);
        }
    }
    if (doc_.hasKey(kBannerMaxVisible)) {
        catalog.maxVisible = doc_.getInt(kBannerMaxVisible);
        if (catalog.maxVisible <= 0) {
            throw ConfigError(Kind::InvalidValue, kBannerMaxVisible);
        }
    }
    if (doc_.hasKey(kBannerStackGap)) {
        catalog.stackGap = doc_.getInt(kBannerStackGap);
        if (catalog.stackGap < 0) {
            throw ConfigError(Kind::InvalidValue, kBannerStackGap);
        }
    }

    // La tabla de iconos es opcional: un TOML sin [icons] no tiene
    // ningún icono (igual que los items del inventario).
    if (doc_.hasKey(kBannerIcons)) {
        for (const std::string& name : doc_.subtableKeys(kBannerIcons)) {
            catalog.icons.emplace(name, readIcon(join(kBannerIcons, name)));
        }
    }
    return catalog;
}

}  // namespace world
