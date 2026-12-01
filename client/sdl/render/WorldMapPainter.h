#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/WorldMapState.h"
#include "sdl/render/PagedModalPainter.h"
#include "world/PixelBox.h"
#include "world/WorldMapConfig.h"
#include "world/WorldMapLayout.h"

namespace sdl {

class PanelPainter;
class PlayerAppearancePainter;
class SdlContext;
class TextRenderer;

// Dibuja el overlay modal del mapa del mundo reutilizando PagedModalPainter
// para el fondo, pergamino, marco y flechas.
class WorldMapPainter {
public:
    WorldMapPainter(SdlContext& context, PanelPainter& panel, TextRenderer& text,
                    const PlayerAppearancePainter& appearancePainter, world::WorldMapConfig config,
                    const std::string& minimapDir);

    void draw(const std::string& activeExterior, const std::vector<game::WorldMapPin>& pins,
              int screenW, int screenH);

private:
    struct ExteriorEntry {
        std::string title;
        std::optional<SDL2pp::Texture> texture;
    };

    world::WorldMapLayout layoutFor(int screenW, int screenH, const std::string& exterior) const;
    void drawPins(const std::vector<game::WorldMapPin>& pins, const world::WorldMapLayout& layout,
                  bool localOnly);
    void drawPinHead(const game::WorldMapPin& pin, const world::WorldMapLayout& layout) const;
    void drawPinLabel(const game::WorldMapPin& pin, const world::WorldMapLayout& layout);

    TextRenderer& text_;
    const PlayerAppearancePainter& appearancePainter_;
    world::WorldMapConfig config_;
    PagedModalPainter modalPainter_;

    std::unordered_map<std::string, ExteriorEntry> exteriors_;
};

}  // namespace sdl
