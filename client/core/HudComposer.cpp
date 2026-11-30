#include "core/HudComposer.h"

#include "game/GameConstants.h"
#include "sdl/render/InventoryHud.h"
#include "world/InventoryLayout.h"

namespace core {

HudComposer::HudComposer(sdl::SdlContext& context, sdl::TextRenderer& text,
                         sdl::InventoryHud& inventoryHud, const world::InventoryLayout& inventory,
                         const world::ObtainedBannerCatalog& banner,
                         const world::NoticeLayout& notice,
                         const world::HudOverlayCatalog& overlays):
        inventoryHud_(inventoryHud),
        banner_(context, banner, inventory.slotDrawWidth()),
        overlays_(context, text, overlays),
        bannerQueue_(banner.durationTicks, banner.maxVisible),
        noticeQueue_(notice.durationTicks),
        noticePainter_(context, text, notice),
        stats_{
                {game::StatKind::Energy, game::FractionStat{}},
                {game::StatKind::Life, game::FractionStat{}},
        } {}

void HudComposer::observe(const game::LocalWorldView& state) {
    // Obtención: evento que manda la fuente (no se deduce del cambio visual).
    for (const game::ViewObtained& obtained: state.obtained) {
        bannerQueue_.push(obtained.contentId);
    }
    bannerQueue_.tick();
    noticeQueue_.observe(state.notices);
}

void HudComposer::resetStats() {
    for (auto& entry: stats_) {
        entry.second.reset();
    }
}

std::map<std::string, double> HudComposer::fillValues(const game::LocalWorldView& state) const {
    std::map<std::string, double> values;
    if (state.playerMaxHealth > 0) {
        values[game::kHudLifeKey] = static_cast<double>(state.playerHealth) / state.playerMaxHealth;
        if (state.playerMaxEnergy > 0) {
            values[game::kHudEnergyKey] =
                    static_cast<double>(state.playerEnergy) / state.playerMaxEnergy;
        }
        return values;
    }
    values[game::kHudEnergyKey] = stats_.at(game::StatKind::Energy).fraction();
    values[game::kHudLifeKey] = stats_.at(game::StatKind::Life).fraction();
    return values;
}

void HudComposer::draw(const game::LocalWorldView& state, const int activeSlot,
                       const bool trashHovered, const std::map<std::string, int>& clockValues) {
    inventoryHud_.draw(state.inventory, activeSlot, trashHovered);
    banner_.draw(bannerQueue_.active());
    noticePainter_.draw(noticeQueue_.active());
    noticeQueue_.tick();
    // Overlays de HUD fijos (arriba a la derecha, etc.): sin cámara, antes
    // del popup y del puntero para que queden encima.
    overlays_.draw(fillValues(state));
    // Valores crudos de las etiquetas: el reloj y la plata (la manda la fuente).
    std::map<std::string, int> labels = clockValues;
    labels[game::kHudGoldKey] = state.gold;
    overlays_.drawLabels(labels);
}

}  // namespace core
