#include "core/modal/WorldMapModal.h"

#include "sdl/context/SdlContext.h"
#include "world/SceneSource.h"
#include "world/WorldMapLayout.h"

namespace core {

WorldMapModal::WorldMapModal(sdl::SdlContext& context, sdl::PanelPainter& panel,
                             sdl::TextRenderer& text,
                             const sdl::PlayerAppearancePainter& appearance,
                             const world::WorldMapConfig& config, const std::string& minimapDir):
        context_(context),
        config_(config),
        state_(),
        painter_(context, panel, text, appearance, config, minimapDir) {}

std::vector<std::string> WorldMapModal::exteriorIds() const {
    std::vector<std::string> ids;
    ids.reserve(config_.exteriors.size());
    for (const world::WorldMapExteriorConfig& exterior: config_.exteriors) {
        ids.push_back(exterior.id);
    }
    return ids;
}

void WorldMapModal::configure(const std::vector<const world::SceneSource*>& sources) {
    state_.configureFromSources(sources, exteriorIds());
}

void WorldMapModal::toggle(const std::string& localMapId) { state_.toggle(localMapId); }

bool WorldMapModal::isOpen() const { return state_.isOpen(); }

void WorldMapModal::close() { state_.close(); }

bool WorldMapModal::overArrow(const int x, const int y) const {
    return world::WorldMapLayout(context_.width(), context_.height(), config_,
                                 world::PixelSize{0, 0})
            .hitsSwitchArrow(x, y);
}

void WorldMapModal::onClick(const game::PointerClick& click, const ModalFrame& /*frame*/) {
    if (overArrow(click.x, click.y)) {
        state_.switchExterior();
    }
}

bool WorldMapModal::overControl(const world::PixelPoint& point, const ModalFrame& /*frame*/) const {
    return overArrow(point.x, point.y);
}

void WorldMapModal::draw(const ModalFrame& frame) {
    painter_.draw(state_.activeExterior(), state_.pinsForActive(frame.state.worldMapPlayers),
                  context_.width(), context_.height());
}

}  // namespace core
