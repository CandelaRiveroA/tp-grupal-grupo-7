#pragma once

#include <map>
#include <string>

#include "game/FractionStat.h"
#include "game/LocalWorldView.h"
#include "game/NoticeQueue.h"
#include "game/ObtainedBannerQueue.h"
#include "sdl/render/HudOverlayPainter.h"
#include "sdl/render/NoticePainter.h"
#include "sdl/render/ObtainedBannerHud.h"

namespace sdl {
class InventoryHud;
class SdlContext;
class TextRenderer;
}  // namespace sdl
namespace world {
class InventoryLayout;
}

namespace core {

// Las piezas fijas de la pantalla que no dependen de la cámara: el
// inventario, el cartel de lo obtenido, los avisos, las barras de vida y
// energía y las etiquetas (reloj y plata). Observa la vista una vez por
// tick y se dibuja después del mundo.
class HudComposer {
public:
    HudComposer(sdl::SdlContext& context, sdl::TextRenderer& text, sdl::InventoryHud& inventoryHud,
                const world::InventoryLayout& inventory, const world::ObtainedBannerCatalog& banner,
                const world::NoticeLayout& notice, const world::HudOverlayCatalog& overlays);

    // Obtenidos y avisos nuevos que manda la fuente de estado.
    void observe(const game::LocalWorldView& state);

    // Día nuevo: los stats simulados arrancan llenos.
    void resetStats();

    // `clockValues` son los valores crudos del reloj del HUD.
    void draw(const game::LocalWorldView& state, int activeSlot, bool trashHovered,
              const std::map<std::string, int>& clockValues);

private:
    // Con el server en línea manda su vida/energía; sin server (offline)
    // sigue mandando la simulación local.
    std::map<std::string, double> fillValues(const game::LocalWorldView& state) const;

    sdl::InventoryHud& inventoryHud_;
    sdl::ObtainedBannerHud banner_;
    sdl::HudOverlayPainter overlays_;
    game::ObtainedBannerQueue bannerQueue_;
    game::NoticeQueue noticeQueue_;
    sdl::NoticePainter noticePainter_;
    // Stats simulados del jugador: hoy los simula el cliente y el server
    // los reemplazará.
    std::map<game::StatKind, game::FractionStat> stats_;
};

}  // namespace core
