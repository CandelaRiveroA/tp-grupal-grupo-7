#pragma once

#include "core/modal/ModalPopup.h"
#include "game/SettingsState.h"
#include "sdl/render/SettingsPainter.h"
#include "world/SettingsLayout.h"

namespace sdl {
class AudioMixer;
class ButtonPainter;
class DigitPainter;
class InputManager;
class PanelPainter;
class SdlContext;
class SheetCache;
class TextRenderer;
}  // namespace sdl
namespace world {
class InventoryLayout;
}

namespace core {

// El popup de configuración (ESC): volúmenes, código QR y abandonar. Los
// volúmenes elegidos se aplican al mixer apenas cambian.
class SettingsModal: public ModalPopup {
public:
    SettingsModal(sdl::SdlContext& context, sdl::PanelPainter& panel, sdl::SheetCache& sheets,
                  sdl::TextRenderer& text, sdl::ButtonPainter& buttons, sdl::DigitPainter& digits,
                  const world::SettingsLayout& layout, const world::InventoryLayout& inventory,
                  sdl::AudioMixer& mixer, const sdl::InputManager& input);

    // El popup cambia según haya o no más de un jugador.
    void setMultiplayer(bool enabled);

    // Abre o cierra. Quien decide si corresponde abrir es el llamador.
    void toggle();

    // ¿Se apretó "abandonar"? Devuelve el pedido y lo limpia.
    bool takeLeaveRequest();

    bool isOpen() const override;
    void close() override;
    // Mientras el botón sigue apretado la perilla sigue al mouse.
    void update(const ModalFrame& frame) override;
    void onClick(const game::PointerClick& click, const ModalFrame& frame) override;
    bool overControl(const world::PixelPoint& point, const ModalFrame& frame) const override;
    void draw(const ModalFrame& frame) override;

private:
    world::PixelBox panel() const;
    world::SettingsBoxes boxes() const;
    void setVolumeFromPointer(world::SoundCategory category, int x);

    sdl::SdlContext& context_;
    sdl::PanelPainter& panel_;
    const world::SettingsLayout& layout_;
    const world::InventoryLayout& inventory_;
    sdl::AudioMixer& mixer_;
    const sdl::InputManager& input_;
    game::SettingsState state_;
    sdl::SettingsPainter painter_;
};

}  // namespace core
