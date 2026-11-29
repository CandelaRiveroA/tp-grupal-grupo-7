#pragma once

#include <array>

#include "world/SoundCategory.h"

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
	const char* file;
	SoundCategory category;
};

// Archivo y categoría de cada SoundId, en el MISMO orden que el enum
// (se indexa por posición). La tabla vive en AudioCatalog.cpp (§9: los
// datos grandes van al .cpp, sin inline).
class SoundCatalog {
public:
	SoundCatalog();

	const SoundSpec& spec(SoundId id) const;

private:
	std::array<SoundSpec, kSoundCount> specs_;
};

}
