#pragma once

#include <array>
#include <string>
#include <vector>

#include "world/SpriteVisual.h"
#include "world/ViewDirection.h"

namespace world {

enum class Layer {
    Body,
    Arms,
    Clothing,
    Accessory,
};

struct LayerFrame {
    Layer layer;
    SheetCell frame;
    int cols = 1;
    int rows = 1;
};

using Pose = std::vector<LayerFrame>;

enum class ActionKind {
    Idle,
    Walk,
    UseTool,

    Water,
    Milk,
    Pickup,

    Carry,

    CarryWalk,

    Attack,

    Damage,

    Death,

    Faint,

    Sword,

    Revive,
    Run,
};

struct ActionData {
    std::vector<Pose> frames;
    bool loops = false;
    int frameTicks = 0;

    std::string sheet;
    int cellWidth = 0;
    int cellHeight = 0;
    int frameCols = 0;
    int frameRows = 0;
};

enum class AppearanceSide {
    Front,
    Side,
    Back,
    Count,
};

enum class AppearanceAnchor {
    Body,
    Head,
    Feet,
    Count,
};

struct AppearanceOption {
    std::array<std::vector<SheetRegion>, static_cast<std::size_t>(AppearanceSide::Count)> sides;
};

struct AppearanceLayerData {
    std::string sheetImage;
    int cellWidth = 0;
    int cellHeight = 0;

    AppearanceAnchor anchor = AppearanceAnchor::Body;

    std::array<std::array<int, 2>, static_cast<std::size_t>(AppearanceSide::Count)> offset{};
    std::vector<AppearanceOption> options;
};

struct SkinAppearanceData {
    std::string paletteSheet;
    int cellWidth = 0;
    int cellHeight = 0;
    int count = 0;
};

struct AppearanceData {
    bool present = false;
    SkinAppearanceData skin;
    AppearanceLayerData hair;
    AppearanceLayerData shirt;
    AppearanceLayerData pants;
    AppearanceLayerData accessory;
};

}  // namespace world
