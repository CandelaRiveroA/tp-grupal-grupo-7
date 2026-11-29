#include "sdl/audio/AudioCatalog.h"

#include <cstddef>

namespace sdl {

SoundCatalog::SoundCatalog()
	: specs_{{
	 {"sfx/movement/step.ogg", SoundCategory::Sfx},
	 {"sfx/farm/rooster.ogg", SoundCategory::Sfx},
	 {"sfx/ui/change_tool.ogg", SoundCategory::Sfx},
	 {"sfx/tools/hammer.ogg", SoundCategory::Sfx},
	 {"sfx/mining/brick2.ogg", SoundCategory::Sfx},
	 {"sfx/mining/discoverMineral.ogg", SoundCategory::Sfx},
	 {"sfx/farm/chicken_cluck.ogg", SoundCategory::Sfx},
	 {"sfx/farm/cow.ogg", SoundCategory::Sfx},
	 {"sfx/tools/shovel.ogg", SoundCategory::Sfx},
	 {"sfx/tools/watering_can.ogg", SoundCategory::Sfx},
	 {"sfx/player/death.ogg", SoundCategory::Sfx},
	 {"sfx/tools/sword.ogg", SoundCategory::Sfx},
	 {"sfx/combat/characterHit.ogg", SoundCategory::Sfx},
	 {"sfx/combat/hitEnemy.ogg", SoundCategory::Sfx},
	 {"sfx/combat/monsterdead.ogg", SoundCategory::Sfx},
	 {"sfx/combat/coldSpell.ogg", SoundCategory::Sfx},
	 {"sfx/combat/fireball.ogg", SoundCategory::Sfx},
	 {"sfx/ui/new_message.ogg", SoundCategory::Sfx},
	 {"sfx/ui/cancel.ogg", SoundCategory::Sfx},
	 {"sfx/tools/doorCreak.ogg", SoundCategory::Sfx},
	 {"sfx/tools/doorCreakReverse.ogg", SoundCategory::Sfx},
	 {"sfx/ui/money.ogg", SoundCategory::Sfx},
	 {"sfx/ui/give_gift.ogg", SoundCategory::Sfx},
	 {"sfx/ui/partidaGanada.ogg", SoundCategory::Sfx},
	}} {}

const SoundSpec& SoundCatalog::spec(const SoundId id) const {
	return specs_[static_cast<std::size_t>(id)];
}

}
