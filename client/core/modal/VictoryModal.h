#pragma once

#include "core/SessionAudio.h"
#include "core/modal/ModalPopup.h"
#include "game/VictoryPopupState.h"
#include "sdl/render/VictoryPopupPainter.h"
#include "world/VictoryLayout.h"

namespace sdl {
class PanelPainter;
class PlayerAppearancePainter;
class SdlContext;
class TextRenderer;
}  // namespace sdl

namespace core {

// La pantalla de victoria del Centro Comunitario: estado y dibujo juntos.
class VictoryModal: public ModalPopup {
public:
    VictoryModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::TextRenderer& text,
                 const sdl::PlayerAppearancePainter& appearance, const world::VictoryConfig& config,
                 SessionAudio& audio);

    // Mira el evento de victoria del estado. Devuelve true solo en el tick
    // en que se abre (y en ese tick suena la música de victoria): quien
    // orquesta cierra lo demás.
    bool observe(const game::LocalWorldView& state);

    bool isOpen() const override;
    // Cierra y corta la música de victoria si sigue sonando.
    void close() override;
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
    void draw(const ModalFrame& frame) override;

private:
    // El botón "continuar", con las mismas cajas que se dibujan.
    bool hitsContinue(int x, int y) const;

    sdl::SdlContext& context_;
    const world::VictoryConfig& config_;
    SessionAudio& audio_;
    game::VictoryPopupState state_;
    sdl::VictoryPopupPainter painter_;
};

}  // namespace core
