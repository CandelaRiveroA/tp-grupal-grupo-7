#include <gtest/gtest.h>

#include "../client/game/AmbientSoundConstants.h"
#include "../client/game/AmbientSoundScheduler.h"
#include "../client/game/LocalWorldView.h"
#include "../client/game/SoundCue.h"

namespace {

game::ViewEntity makeEntity(world::CreatureKind kind, int id) {
    game::ViewEntity e{};
    e.kind = kind;
    e.id = id;
    return e;
}

}  // namespace

// Una gallina recién registrada no suena en el primer tick.
TEST(AmbientSoundSchedulerTest, NoSoundOnFirstTick) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Chicken, 1),
    };
    const auto& events = sched.update(entities, 0);
    EXPECT_TRUE(events.empty());
}

// La gallina suena a más tardar en kMaxAmbientSoundPeriodTicks + 1.
TEST(AmbientSoundSchedulerTest, ChickenEmitsCueWithinMaxPeriod) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Chicken, 1),
    };
    bool heard = false;
    for (int it = 0; it <= game::kMaxAmbientSoundPeriodTicks + 1 && !heard; ++it) {
        for (const auto& ev : sched.update(entities, it)) {
            if (ev.cue == game::CueKind::ChickenCluck && ev.emitterId == 1) {
                heard = true;
            }
        }
    }
    EXPECT_TRUE(heard);
}

// Una vaca también emite su cue propio.
TEST(AmbientSoundSchedulerTest, CowEmitsCowMoo) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Cow, 2),
    };
    bool heard = false;
    for (int it = 0; it <= game::kMaxAmbientSoundPeriodTicks + 1 && !heard; ++it) {
        for (const auto& ev : sched.update(entities, it)) {
            if (ev.cue == game::CueKind::CowMoo && ev.emitterId == 2) {
                heard = true;
            }
        }
    }
    EXPECT_TRUE(heard);
}

// Un esqueleto no emite cues.
TEST(AmbientSoundSchedulerTest, NoSoundForEnemies) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Skeleton, 3),
    };
    bool heard = false;
    for (int it = 0; it <= game::kMaxAmbientSoundPeriodTicks + 1 && !heard; ++it) {
        for (const auto& ev : sched.update(entities, it)) {
            (void)ev;
            heard = true;
        }
    }
    EXPECT_FALSE(heard);
}

// Al quitar la entidad de la lista se olvida su track.
TEST(AmbientSoundSchedulerTest, ForgetsRemovedEntity) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Chicken, 1),
    };
    // Avanzamos hasta que haya sonado una vez para asegurar que tiene track.
    for (int it = 0; it <= game::kMaxAmbientSoundPeriodTicks + 1; ++it) {
        sched.update(entities, it);
    }
    // Sin entidades, actualizar no devuelve nada.
    const auto& events = sched.update({}, game::kMaxAmbientSoundPeriodTicks + 2);
    EXPECT_TRUE(events.empty());
}

// Dos gallinas suenan de forma independiente: sus periodos difieren por semilla.
TEST(AmbientSoundSchedulerTest, TwoChickensAroundSameTime) {
    game::AmbientSoundScheduler sched;
    std::vector<game::ViewEntity> entities = {
        makeEntity(world::CreatureKind::Chicken, 10),
        makeEntity(world::CreatureKind::Chicken, 11),
    };
    std::set<int> heard;
    for (int it = 0; it <= game::kMaxAmbientSoundPeriodTicks + 1; ++it) {
        for (const auto& ev : sched.update(entities, it)) {
            heard.insert(ev.emitterId);
        }
    }
    EXPECT_EQ(heard.size(), 2u);
}
