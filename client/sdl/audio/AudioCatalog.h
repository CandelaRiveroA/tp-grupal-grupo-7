#pragma once

#include <array>
#include <string>

#include "world/SoundCategory.h"
#include "world/SoundFileCatalog.h"

namespace sdl {

using SoundCategory = world::SoundCategory;

enum class SoundId {
    Step,
    RoosterCrow,
    ToolSwitch,
    MineralHit,
    MineralCrack,
    MineralObtained,
    ChickenCluck,
    CowMoo,
    ShovelDig,
    WateringCanPour,
    Death,
    SwordSwing,
    CharacterHit,
    EnemyHit,
    MonsterDead,
    ColdSpell,
    Fireball,
    NewMessage,
    Cancel,
    ChestOpen,
    ChestClose,
    Money,
    GiveGift,
    VictoryWon,
};

constexpr int kSoundCount = static_cast<int>(SoundId::VictoryWon) + 1;

struct SoundSpec {
    std::string file;
    SoundCategory category;
};

// Archivo y categoría de cada SoundId, en el MISMO orden que el enum (se
// indexa por posición). Sale de audio/sounds.toml: exige que cada SoundId
// tenga su entrada y que no sobre ninguna (ConfigError si no).
class SoundCatalog {
public:
    explicit SoundCatalog(const world::SoundFileCatalog& files);

    const SoundSpec& spec(SoundId id) const;

private:
    std::array<SoundSpec, kSoundCount> specs_;
};

}  // namespace sdl
