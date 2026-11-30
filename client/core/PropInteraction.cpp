#include "core/PropInteraction.h"

#include <string>

#include "core/SessionAudio.h"
#include "game/FurnitureKey.h"

namespace core {

PropInteraction::PropInteraction(game::PropAnimator& props, const world::NpcCatalog& npcs,
                                 game::GameClient& client, SessionAudio& audio):
        props_(props),
        npcs_(npcs),
        client_(client),
        audio_(audio),
        sounds_{
                {game::PropMotion::Opening, sdl::SoundId::ChestOpen},
                {game::PropMotion::Closing, sdl::SoundId::ChestClose},
        } {}

void PropInteraction::observePlaced(const game::LocalWorldView& view, const int iteration) {
    for (const auto& piece: view.placedFurniture) {
        const world::NpcDef* def = npcs_.find(piece.contentId);
        if (def == nullptr || !def->isContainer()) {
            continue;
        }
        const auto motion = props_.setOpen(game::FurnitureKey().of(piece), piece.open,
                                           static_cast<int>(def->body.frames.size()),
                                           def->body.frameTicks, iteration);
        if (motion) {
            audio_.play(sounds_.at(*motion));
        }
    }
}

void PropInteraction::clickNpc(const world::NpcDef& npc, const world::NpcCells& cells,
                               const int iteration) {
    if (!npc.isContainer()) {
        toggle(npc.id, npc, iteration);
        return;
    }
    const auto cell = npc.cellIn(cells);
    client_.sendCommand(protocol::OpenContainerMessage{
            static_cast<uint16_t>(cell.column),
            static_cast<uint16_t>(cell.row + npc.body.span.rows - 1)});
}

bool PropInteraction::openFurniture(const game::ViewFurniture& furniture) {
    const world::NpcDef* def = npcs_.find(furniture.contentId);
    if (def == nullptr || !def->isContainer() || !furniture.interactive) {
        return false;
    }
    client_.sendCommand(protocol::OpenContainerMessage{static_cast<uint16_t>(furniture.cellX),
                                                       static_cast<uint16_t>(furniture.cellY)});
    return true;
}

bool PropInteraction::toggle(const std::string& key, const world::NpcDef& def,
                             const int iteration) {
    const std::optional<game::PropMotion> motion = props_.toggle(
            key, static_cast<int>(def.body.frames.size()), def.body.frameTicks, iteration);
    if (!motion.has_value()) {
        return false;
    }
    audio_.play(sounds_.at(*motion));
    return true;
}

}  // namespace core
