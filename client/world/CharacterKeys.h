#pragma once

#include <array>

namespace world {

// Claves de characters.toml y enemies.toml (CharacterTomlReader).
constexpr std::array<const char*, 4> kCharacterDirectionKeys = {"front", "back", "left", "right"};
// Claves del TOML (datos, no lógica; sección 1 del contrato).
constexpr const char* kCharacterFrames = "frames";
constexpr const char* kCharacterFramesFrom = "frames_from";
constexpr const char* kCharacterReverse = "reverse";
constexpr const char* kCharacterLoops = "loops";
constexpr const char* kCharacterFrame = "frame";
constexpr const char* kCharacterSheet = "sheet";
constexpr const char* kCharacterGrid = "grid";
constexpr const char* kCharacterDrawn = "drawn";
constexpr const char* kCharacterFrameCells = "frame_cells";
constexpr const char* kCharacterCadence = "cadence";
constexpr const char* kCharacterStep = "step";
constexpr const char* kCharacterMirrored = "mirrored";
constexpr const char* kCharacterHold = "hold";
constexpr const char* kCharacterOffsetY = "offset_y";
constexpr const char* kCharacterScale = "scale";
constexpr const char* kCharacterContentScale = "content_scale";
// Apariencia personalizable.
constexpr const char* kCharacterAppearance = "appearance";
constexpr const char* kCharacterSkin = "skin";
constexpr const char* kCharacterHair = "hair";
constexpr const char* kCharacterShirt = "shirt";
constexpr const char* kCharacterPants = "pants";
constexpr const char* kCharacterAccessory = "accessory";
constexpr const char* kCharacterOption = "option";
constexpr const char* kCharacterOffset = "offset";
constexpr const char* kCharacterCount = "count";
constexpr const char* kCharacterFront = "front";
constexpr const char* kCharacterSide = "side";
constexpr const char* kCharacterBack = "back";
constexpr const char* kCharacterAnchor = "anchor";
constexpr std::array<const char*, 3> kCharacterAppearanceSideKeys = {
        kCharacterFront, kCharacterSide, kCharacterBack};
// Anclas de dibujo de una capa, en el orden del enum AppearanceAnchor.
constexpr std::array<const char*, 3> kCharacterAppearanceAnchorKeys = {"body", "head", "feet"};

}  // namespace world
