#pragma once

#include <map>

#include <SDL2pp/SDL2pp.hh>

#include "core/StartupSequence.h"
#include "world/NpcCatalog.h"
#include "world/SceneDescription.h"

namespace game {
class LocalWorldView;
class ViewMotion;
class ActionResolver;
}  // namespace game
namespace sdl {
class AudioPlayer;
class Renderer;
class SdlContext;
class Viewport;
}  // namespace sdl
namespace world {
class Scenario;
}

namespace core {

class StartupScreens {
public:
    StartupScreens(sdl::SdlContext& context, sdl::Renderer& renderer, sdl::AudioPlayer& audio,
                   const world::Scenario& scenario, const sdl::Viewport& viewport);

    // `timeOfDay` va hasta drawWorld: el fade dibuja la escena con
    // los mismos elementos filtrados que el frame normal (si no,
    // durante el fade se verían las dos ventanas a la vez).
    bool draw(GamePhase phase, int it, const game::LocalWorldView& state,
              const game::ViewMotion& motion, const game::ActionResolver& actionResolver,
              world::TimeOfDay timeOfDay, const world::NpcCells& npcCells) const;

private:
    // Lo que necesita cada pantalla de inicio para dibujarse.
    struct StartupFrame {
        int it;
        const game::LocalWorldView& state;
        const game::ViewMotion& motion;
        const game::ActionResolver& actionResolver;
        world::TimeOfDay timeOfDay;
        const world::NpcCells& npcCells;
    };

    using PhaseDrawer = void (StartupScreens::*)(const StartupFrame&) const;

    void drawIntro(const StartupFrame& frame) const;
    void drawFadeIn(const StartupFrame& frame) const;

    sdl::SdlContext& context_;
    sdl::Renderer& renderer_;
    sdl::AudioPlayer& audio_;
    const world::Scenario& scenario_;
    const sdl::Viewport& viewport_;

    const SDL2pp::Color introBackground_;

    // Pantalla de cada fase de inicio (convención §4: tabla, no switch).
    // Una fase sin fila (Playing) no dibuja acá.
    std::map<GamePhase, PhaseDrawer> phaseDrawers_;
};

}  // namespace core
