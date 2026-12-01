#include "core/ActionSounds.h"

#include <algorithm>
#include <set>

namespace core {

ActionSounds::ActionSounds(const world::CharacterCatalog& characters,
                           const ActionSoundTable& table):
        characters_(characters), table_(table) {}

int ActionSounds::lastFrameTick(const game::ActionStart& start) const {
    const world::CreatureData& creature = characters_.dataFor(start.kind);
    const world::DirectionAppearance& dir = creature.directions[static_cast<int>(start.facing)];
    const auto action = dir.actions.find(start.action);
    if (action == dir.actions.end() || action->second.frames.empty()) {
        return 0;  // sin datos de la acción: suena al empezar
    }
    const world::ActionData& data = action->second;
    const int frames = static_cast<int>(data.frames.size());
    return (frames - 1) * data.frameTicks;
}

std::vector<sdl::SoundId> ActionSounds::update(const game::LocalWorldView& view,
                                               const int iteration) {
    std::vector<sdl::SoundId> sounds;
    std::set<sdl::SoundId> alreadyQueued;

    // Sonidos agendados (LastFrame): suenan al llegar su tick, pero
    // solo si la acción sigue viva. Si la entidad cambió de acción
    // (el ataque se cortó antes del último cuadro) o desapareció, el
    // pendiente se descarta.
    for (auto it = pending_.begin(); it != pending_.end();) {
        const auto found = std::find_if(
                view.entities.begin(), view.entities.end(),
                [&it](const game::ViewEntity& candidate) { return candidate.id == it->entityId; });
        const game::ViewEntity* entity = found == view.entities.end() ? nullptr : &*found;
        if (entity == nullptr || entity->action != it->action) {
            it = pending_.erase(it);
            continue;
        }
        if (iteration >= it->dueIteration) {
            if (alreadyQueued.insert(it->sound).second) {
                sounds.push_back(it->sound);
            }
            it = pending_.erase(it);
            continue;
        }
        ++it;
    }

    // Flancos de este tick: los de Start suenan de una; los de
    // LastFrame se agendan para el último cuadro de la animación.
    for (const game::ActionStart& start: cue_.update(view)) {
        const auto sound = table_.sounds.find({start.kind, start.action});
        if (sound == table_.sounds.end()) {
            continue;
        }
        if (sound->second.moment == ActionSoundMoment::Start) {
            if (alreadyQueued.insert(sound->second.sound).second) {
                sounds.push_back(sound->second.sound);
            }
            continue;
        }
        pending_.push_back(PendingSound{start.id, start.action, iteration + lastFrameTick(start),
                                        sound->second.sound});
    }
    return sounds;
}

}  // namespace core
