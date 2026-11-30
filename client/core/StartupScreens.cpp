#include "core/StartupScreens.h"

#include "core/Constants.h"
#include "sdl/audio/AudioPlayer.h"
#include "sdl/context/SdlContext.h"
#include "sdl/render/Renderer.h"
#include "world/Scenario.h"

namespace core {

StartupScreens::StartupScreens(sdl::SdlContext& context, sdl::Renderer& renderer,
                               sdl::AudioPlayer& audio, const world::Scenario& scenario,
                               const sdl::Viewport& viewport):
        context_(context),
        renderer_(renderer),
        audio_(audio),
        scenario_(scenario),
        viewport_(viewport),
        introBackground_(0, 0, 0, 255),
        phaseDrawers_{
                {GamePhase::Intro, &StartupScreens::drawIntro},
                {GamePhase::FadeIn, &StartupScreens::drawFadeIn},
        } {}

bool StartupScreens::draw(GamePhase phase, int it, const game::LocalWorldView& state,
                          const game::ViewMotion& motion,
                          const game::ActionResolver& actionResolver,
                          const world::TimeOfDay timeOfDay, const world::NpcCells& npcCells) const {
    const auto drawer = phaseDrawers_.find(phase);
    if (drawer == phaseDrawers_.end()) {
        return false;
    }
    (this->*(drawer->second))(StartupFrame{it, state, motion, actionResolver, timeOfDay, npcCells});
    return true;
}

void StartupScreens::drawIntro(const StartupFrame& frame) const {
    if (frame.it == kFirstIteration) {
        audio_.play(sdl::SoundId::RoosterCrow);
    }
    context_.clear(introBackground_);
    context_.present();
}

void StartupScreens::drawFadeIn(const StartupFrame& frame) const {
    renderer_.drawWorld(scenario_.scene(), frame.state, frame.motion, frame.actionResolver,
                        frame.it, viewport_, frame.timeOfDay, frame.npcCells);
    const int alpha = fadeOutAlphaFor(frame.it);
    context_.fillRect(SDL2pp::Rect(0, 0, context_.width(), context_.height()),
                      SDL2pp::Color(0, 0, 0, static_cast<Uint8>(alpha)));
    context_.present();
}

}  // namespace core
