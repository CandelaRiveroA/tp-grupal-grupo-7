#pragma once

#include <map>
#include <random>
#include <vector>

#include "game/SoundCue.h"
#include "world/CreatureCatalog.h"

namespace game {

struct ViewEntity;

// Reloj de los sonidos ambientales de las entidades (cacareo, mugido).
// Presentación pura: no cambia el estado ni conoce SDL. Cada entidad con
// cue propio lleva su propio período, así los animales no se sincronizan.
class AmbientSoundScheduler {
public:
    AmbientSoundScheduler();

    // Recorre las entidades del tick, olvida las que ya no están y
    // devuelve los cues que vencen en `iteration`. El vector vale hasta
    // el próximo update.
    const std::vector<ViewSoundEvent>& update(const std::vector<ViewEntity>& entities,
                                              int iteration);

private:
    struct Track {
        world::CreatureKind kind;
        int nextIteration;
    };

    int randomPeriod();

    SoundCueCatalog cues_;
    std::map<int, Track> tracks_;
    std::vector<ViewSoundEvent> events_;
    std::mt19937 random_;
};

}  // namespace game
