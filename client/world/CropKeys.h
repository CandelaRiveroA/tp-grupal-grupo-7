#pragma once

#include <cstddef>

namespace world {

// Claves de crops.toml (CropTomlReader).
constexpr const char* kCropSheetImage = "sheet.image";
constexpr const char* kCropSheetCell = "sheet.cell";
constexpr const char* kCropPlantScale = "plant.scale";
constexpr const char* kCropHarvestScale = "plant.harvest_scale";
constexpr const char* kCrops = "crops";
constexpr const char* kCropSackId = "sack_id";
constexpr const char* kCropSack = "sack";
constexpr const char* kCropSeed = "seed";
constexpr const char* kCropGrowth = "growth";
constexpr const char* kCropQualities = "qualities";
constexpr const char* kCropDroppable = "droppable";
// Etapas fijas del ciclo de vida: 5 crecimientos y 5 calidades.
constexpr std::size_t kCropStageCount = 5;

}  // namespace world
