#include "world/CropTomlReader.h"

#include <utility>
#include <vector>

#include "world/ConfigError.h"
#include "world/CropKeys.h"

namespace world {

using Kind = ConfigErrorKind;

CropTomlReader::CropTomlReader(const tomlcfg::TomlDocument& doc): doc_(doc) {}

std::array<CropQuality, 5> CropTomlReader::qualityOrder() const {
    return {CropQuality::Base, CropQuality::Good, CropQuality::Excellent, CropQuality::Incredible,
            CropQuality::Perfect};
}

SpriteVisual CropTomlReader::readSprite(const std::string& sheet, int cellWidth, int cellHeight,
                                        const std::string& cellPath) const {
    const SheetCell cell(doc_, cellPath);
    SpriteVisual visual;
    visual.sheetImage = sheet;
    visual.cellWidth = cellWidth;
    visual.cellHeight = cellHeight;
    visual.col = cell.col;
    visual.row = cell.row;
    return visual;
}

std::vector<SpriteVisual> CropTomlReader::readStages(const std::string& sheet, int cellWidth,
                                                     int cellHeight,
                                                     const std::string& path) const {
    const std::size_t count = doc_.arraySize(path);
    if (count != kCropStageCount) {
        throw ConfigError(Kind::InvalidValue, path);
    }
    std::vector<SpriteVisual> stages;
    for (std::size_t i = 0; i < count; ++i) {
        stages.push_back(readSprite(sheet, cellWidth, cellHeight, path_.index(path, i)));
    }
    return stages;
}

CropDefinition CropTomlReader::readCrop(const std::string& base, const std::string& sheet,
                                        int cellWidth, int cellHeight) const {
    CropDefinition definition;
    const std::string sackIdPath = path_.join(base, kCropSackId);
    definition.sackId = doc_.getString(sackIdPath);
    if (definition.sackId.empty()) {
        throw ConfigError(Kind::InvalidValue, sackIdPath);
    }
    definition.sack = readSprite(sheet, cellWidth, cellHeight, path_.join(base, kCropSack));
    definition.seed = readSprite(sheet, cellWidth, cellHeight, path_.join(base, kCropSeed));
    definition.growth = readStages(sheet, cellWidth, cellHeight, path_.join(base, kCropGrowth));

    // Calidades: las 5 celdas en el orden fijo del ciclo (base ->
    // perfecta) se indexan por la calidad que representan.
    const std::string qualitiesPath = path_.join(base, kCropQualities);
    const std::vector<SpriteVisual> cells = readStages(sheet, cellWidth, cellHeight, qualitiesPath);
    const std::array<CropQuality, 5> order = qualityOrder();
    for (std::size_t i = 0; i < kCropStageCount; ++i) {
        definition.qualities.emplace(order[i], cells[i]);
    }

    const std::string droppablePath = path_.join(base, kCropDroppable);
    definition.droppable = doc_.hasKey(droppablePath) && doc_.getBool(droppablePath);
    return definition;
}

CropCatalog CropTomlReader::read() const {
    const std::string sheetPath = kCropSheetImage;
    const std::string sheet = doc_.getString(sheetPath);
    if (sheet.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string cellPath = kCropSheetCell;
    const std::array<int, 2> cell = doc_.getIntArray<2>(cellPath);
    if (cell[0] <= 0 || cell[1] <= 0) {
        throw ConfigError(Kind::InvalidValue, cellPath);
    }

    CropCatalog catalog;

    const std::string scalePath = kCropPlantScale;
    const double scale = doc_.getDouble(scalePath);
    if (scale <= 0.0) {
        throw ConfigError(Kind::InvalidValue, scalePath);
    }
    catalog.setPlantScale(scale);

    const std::string harvestPath = kCropHarvestScale;
    const double harvestScale = doc_.getDouble(harvestPath);
    if (harvestScale <= 0.0) {
        throw ConfigError(Kind::InvalidValue, harvestPath);
    }
    catalog.setHarvestScale(harvestScale);

    for (const std::string& cropId: doc_.subtableKeys(kCrops)) {
        // cropId = nombre de la subtabla (contentId del PRODUCTO
        // cosechado). No se traduce a ningún enum: el inventario es
        // genérico.
        catalog.setEntry(cropId, readCrop(path_.join(kCrops, cropId), sheet, cell[0], cell[1]));
    }
    return catalog;
}

}  // namespace world
