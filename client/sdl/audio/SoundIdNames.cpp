#include "sdl/audio/SoundIdNames.h"

namespace sdl {

SoundIdNames::SoundIdNames():
        names_{
                {"step", SoundId::Step},
                {"rooster_crow", SoundId::RoosterCrow},
                {"tool_switch", SoundId::ToolSwitch},
                {"mineral_hit", SoundId::MineralHit},
                {"mineral_crack", SoundId::MineralCrack},
                {"mineral_obtained", SoundId::MineralObtained},
                {"chicken_cluck", SoundId::ChickenCluck},
                {"cow_moo", SoundId::CowMoo},
                {"shovel_dig", SoundId::ShovelDig},
                {"watering_can_pour", SoundId::WateringCanPour},
                {"death", SoundId::Death},
                {"sword_swing", SoundId::SwordSwing},
                {"character_hit", SoundId::CharacterHit},
                {"enemy_hit", SoundId::EnemyHit},
                {"monster_dead", SoundId::MonsterDead},
                {"cold_spell", SoundId::ColdSpell},
                {"fireball", SoundId::Fireball},
                {"new_message", SoundId::NewMessage},
                {"cancel", SoundId::Cancel},
                {"chest_open", SoundId::ChestOpen},
                {"chest_close", SoundId::ChestClose},
                {"money", SoundId::Money},
                {"give_gift", SoundId::GiveGift},
                {"victory_won", SoundId::VictoryWon},
        } {}

std::optional<SoundId> SoundIdNames::find(const std::string& name) const {
    const auto it = names_.find(name);
    if (it == names_.end()) {
        return std::nullopt;
    }
    return it->second;
}

const std::map<std::string, SoundId>& SoundIdNames::entries() const { return names_; }

}  // namespace sdl
