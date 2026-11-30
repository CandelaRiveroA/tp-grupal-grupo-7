#pragma once

#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "sdl/context/SdlConstants.h"
#include "world/Color.h"

namespace core {
class WindowConfig;
}

namespace sdl {

class SdlContext {
public:
    explicit SdlContext(const core::WindowConfig& config);
    ~SdlContext();

    SdlContext(const SdlContext&) = delete;
    SdlContext& operator=(const SdlContext&) = delete;

    void clear(const SDL2pp::Color& color);
    void fillRect(const SDL2pp::Rect& rect, const SDL2pp::Color& color);

    // world::Color (enteros 0..255) -> SDL2pp::Color. Única conversión
    // del cliente: los painters no la repiten.
    SDL2pp::Color toSdlColor(const world::Color& color) const;

    // Rellena multiplicando lo ya dibujado por el color (SDL_BLENDMODE_MOD):
    // el negro sigue negro, el resto se tiñe. Restaura la mezcla normal.
    void fillRectMultiply(const SDL2pp::Rect& rect, const SDL2pp::Color& color);

    SDL2pp::Texture createTexture(const std::string& path);
    std::optional<SDL2pp::Texture> tryLoadTexture(const std::string& path);

    // Igual, pero desde una superficie ya renderizada (p. ej. texto):
    // la convierte en textura sin dibujarla todavía.
    SDL2pp::Texture createTexture(SDL2pp::Surface& surface);

    // Textura de escritura para composiciones por frame (la apariencia
    // del jugador): se actualiza con Texture::Update sin recrearla.
    SDL2pp::Texture createStreamingTexture(int width, int height, Uint32 format);

    // Dibuja una superficie ya renderizada (p. ej. texto de una
    // fuente): la convierte en textura y la pega en dest.
    void drawSurface(SDL2pp::Surface& surface, const SDL2pp::Rect& dest);

    void drawTexture(SDL2pp::Texture& texture, const SDL2pp::Rect& src, const SDL2pp::Rect& dest,
                     Flip flip = Flip::None, double angle = 0.0,
                     SDL2pp::Optional<SDL2pp::Point> center = SDL2pp::NullOpt);

    void present();

    // Dictado de texto (chat): lo prenden/apagan la sesión, dueña de la
    // ventana.
    void startTextInput();
    void stopTextInput();

    int width() const;
    int height() const;

private:
    SDL2pp::SDL sdl_;
    SDL2pp::SDLTTF sdlTtf_;
    SDL2pp::Window window_;
    SDL2pp::Renderer renderer_;
};

}  // namespace sdl
