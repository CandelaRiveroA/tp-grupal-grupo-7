#pragma once

#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "world/Color.h"
#include "world/FontCatalog.h"
#include "world/InventoryLayout.h"
#include "world/WorldConstants.h"

namespace sdl {
class SdlContext;
}

namespace sdl {

// Único dueño de la fuente de texto (SDL2pp::Font): la herramienta
// genérica "poner texto" del cliente. Cualquier HUD, popup o aviso que
// necesite letras dibuja por acá (texto centrado en una caja, con un
// color); nadie más toca SDL_ttf. Las fuentes por tamaño se cachean.
class TextRenderer {
public:
    TextRenderer(SdlContext& context, const world::FontCatalog& font);

    // Dibuja el texto centrado en la caja, con el tamaño por defecto de
    // la fuente.
    void draw(const std::string& text, const world::PixelBox& box, const world::Color& color);

    // Lo mismo con un tamaño de fuente propio (px).
    void draw(const std::string& text, const world::PixelBox& box, const world::Color& color,
              int size);

    // Con tamaño propio y, opcionalmente, en negrita (el estilo bold de
    // SDL_ttf sobre la misma fuente: no hay un archivo bold aparte).
    // `face` elige la fuente por nombre (FontCatalog::faces); sin él, la
    // "default".
    void draw(const std::string& text, const world::PixelBox& box, const world::Color& color,
              int size, bool bold, const std::string& face = world::kDefaultFontFace);

    // Texto alineado a la izquierda: respeta los saltos de línea y
    // ajusta las palabras al ancho de la caja.
    void drawLeftWrapped(const std::string& text, const world::PixelBox& box,
                         const world::Color& color, int size, int lineGap,
                         const std::string& face = world::kDefaultFontFace);

    int wrappedHeight(const std::string& text, int size, int width, int lineGap,
                      const std::string& face = world::kDefaultFontFace);

    // Una línea alineada a la izquierda y centrada en vertical.
    void drawLeft(const std::string& text, const world::PixelBox& box, const world::Color& color,
                  int size, bool bold = false, const std::string& face = world::kDefaultFontFace);

    // Ancho en px del texto con esa fuente (wrap y cursor).
    int textWidth(const std::string& text, int size, bool bold = false,
                  const std::string& face = world::kDefaultFontFace);

    // Texto envuelto a maxWidth como textura, el wrap lo hace SDL_ttf
    SDL2pp::Texture renderWrapped(const std::string& text, int size, const world::Color& color,
                                  int maxWidth, const std::string& face = world::kDefaultFontFace);

private:
    SDL2pp::Font& fontFor(const std::string& face, int size, bool bold);

    std::vector<std::vector<std::string>> wrapParagraphs(const std::string& text,
                                                         SDL2pp::Font& font, int width);
    std::vector<std::string> wrapParagraph(const std::string& paragraph, SDL2pp::Font& font,
                                           int width);

    void drawLine(const std::string& line, int x, int y, SDL2pp::Font& font,
                  const SDL2pp::Color& ink);

    SdlContext& context_;
    world::FontCatalog font_;
    // Una fuente abierta por (cara, tamaño, negrita).
    std::map<std::tuple<std::string, int, bool>, SDL2pp::Font> fonts_;
};

}  // namespace sdl
