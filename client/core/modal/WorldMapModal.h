#pragma once

#include <string>
#include <vector>

#include "core/modal/ModalPopup.h"
#include "game/WorldMapState.h"
#include "sdl/render/WorldMapPainter.h"
#include "world/WorldMapConfig.h"

namespace sdl {
class PanelPainter;
class PlayerAppearancePainter;
class SdlContext;
class TextRenderer;
}  // namespace sdl
namespace world {
class SceneSource;
}

namespace core {

// El mapa del mundo (tecla M): qué exterior se ve, dónde están los
// jugadores y la flecha que cambia de exterior.
class WorldMapModal: public ModalPopup {
public:
    WorldMapModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                  const sdl::PlayerAppearancePainter& appearance,
                  const world::WorldMapConfig& config, const std::string& minimapDir);

    // De qué mapas del mundo se arma (las fuentes de escena) y cuáles son
    // exteriores.
    void configure(const std::vector<const world::SceneSource*>& sources);

    // Abre o cierra desde el mapa donde está el jugador local.
    void toggle(const std::string& localMapId);

    bool isOpen() const override;
    void close() override;
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
    void draw(const ModalFrame& frame) override;

private:
    // Ids de los exteriores declarados en la configuración.
    std::vector<std::string> exteriorIds() const;

    // ¿El punto está sobre la flecha que cambia de exterior?
    bool overArrow(int x, int y) const;

    sdl::SdlContext& context_;
    world::WorldMapConfig config_;
    game::WorldMapState state_;
    sdl::WorldMapPainter painter_;
};

}  // namespace core
