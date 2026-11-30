#include "core/modal/SettingsModal.h"

#include <optional>

#include "sdl/audio/AudioMixer.h"
#include "sdl/context/SdlContext.h"
#include "sdl/input/InputManager.h"
#include "sdl/render/PanelPainter.h"
#include "world/InventoryLayout.h"

namespace core {

SettingsModal::SettingsModal(sdl::SdlContext& context, sdl::PanelPainter& panel,
                             sdl::SheetCache& sheets, sdl::TextRenderer& text,
                             sdl::ButtonPainter& buttons, sdl::DigitPainter& digits,
                             const world::SettingsLayout& layout,
                             const world::InventoryLayout& inventory, sdl::AudioMixer& mixer,
                             const sdl::InputManager& input):
        context_(context),
        panel_(panel),
        layout_(layout),
        inventory_(inventory),
        mixer_(mixer),
        input_(input),
        state_(layout.defaultVolumes()),
        painter_(context, sheets, text, buttons, digits, layout) {
    // El volumen inicial rige desde el primer sonido.
    mixer_.apply(state_.volumes());
}

void SettingsModal::setMultiplayer(const bool enabled) { state_.setMultiplayer(enabled); }

void SettingsModal::toggle() { state_.toggle(); }

bool SettingsModal::takeLeaveRequest() { return state_.takeLeaveRequest(); }

bool SettingsModal::isOpen() const { return state_.isOpen(); }

void SettingsModal::close() { state_.close(); }

world::PixelBox SettingsModal::panel() const {
    return inventory_.centeredBox(context_.width(), context_.height(), layout_.grid.columns,
                                  layout_.grid.rows);
}

world::SettingsBoxes SettingsModal::boxes() const {
    return layout_.boxes(panel(), state_.isMultiplayer());
}

void SettingsModal::update(const ModalFrame& /*frame*/) {
    const std::optional<world::SoundCategory>& category = state_.dragging();
    if (!category.has_value()) {
        return;
    }
    if (!input_.pointerHeld()) {
        state_.endDrag();
        return;
    }
    setVolumeFromPointer(*category, input_.mousePosition().x);
}

void SettingsModal::setVolumeFromPointer(const world::SoundCategory category, const int x) {
    for (const world::VolumeRowBoxes& row: boxes().volume) {
        if (row.category == category) {
            state_.setVolume(category, layout_.slider.percentAt(row.track, x));
        }
    }
    mixer_.apply(state_.volumes());
}

void SettingsModal::onClick(const game::PointerClick& click, const ModalFrame& frame) {
    const world::SettingsBoxes current = boxes();
    const world::PixelPoint point{click.x, click.y};
    if (layout_.onQrButton(current, point)) {
        // Con el código a la vista el botón ya no está: el click no pide nada.
        if (!state_.codeShown()) {
            state_.requestQr();
            if (state_.takeQrRequest()) {
                state_.setQrCode(frame.state.joinCode);
            }
        }
        return;
    }
    if (layout_.onLeaveButton(current, point)) {
        state_.requestLeave();
        return;
    }
    if (const std::optional<world::SoundCategory> category = layout_.sliderAt(current, point)) {
        state_.beginDrag(*category);
        setVolumeFromPointer(*category, click.x);
    }
}

bool SettingsModal::overControl(const world::PixelPoint& point, const ModalFrame& /*frame*/) const {
    const world::SettingsBoxes current = boxes();
    const bool overCodeButton = !state_.codeShown() && layout_.onQrButton(current, point);
    return overCodeButton || layout_.onLeaveButton(current, point) ||
           layout_.sliderAt(current, point).has_value();
}

void SettingsModal::draw(const ModalFrame& /*frame*/) {
    const world::PixelBox box = panel();
    panel_.drawPanel(box, layout_.grid.columns, layout_.grid.rows);
    painter_.draw(state_, box);
}

}  // namespace core
