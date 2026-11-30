#include "SdlContext.h"

#include <exception>

#include <SDL2/SDL.h>

#include "core/WindowConfig.h"
#include "sdl/context/SdlConstants.h"
#include "sdl/log/Logger.h"

namespace sdl {

SdlContext::SdlContext(const core::WindowConfig& config):
        sdl_(SDL_INIT_VIDEO),
        sdlTtf_(),
        window_(config.title(), SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, config.width(),
                config.height(), SDL_WINDOW_SHOWN),
        renderer_(window_, -1, SDL_RENDERER_ACCELERATED) {

    if (!config.iconPath().empty()) {
        try {
            SDL2pp::Surface icon(config.iconPath());
            SDL_SetWindowIcon(window_.Get(), icon.Get());
        } catch (const std::exception& error) {
            // El ícono es decorativo: se juega igual, pero se avisa.
            Logger().warning(error.what());
        }
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, kNearestScaleQuality);

    // Ventana de tamaño FIJO: no se puede agrandar ni achicar (ni
    // estirar ni maximizar). El viewport, la cámara y los HUDs se
    // calculan para este tamaño y no siguen un resize.
    SDL_SetWindowMinimumSize(window_.Get(), config.width(), config.height());
    SDL_SetWindowMaximumSize(window_.Get(), config.width(), config.height());

    // El puntero se dibuja con el asset del juego (CursorPainter): el
    // del sistema se oculta para no tener dos cursores.
    SDL_ShowCursor(SDL_DISABLE);

    renderer_.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
}

SdlContext::~SdlContext() = default;

void SdlContext::clear(const SDL2pp::Color& color) {
    renderer_.SetDrawColor(color);
    renderer_.Clear();
}

void SdlContext::fillRect(const SDL2pp::Rect& rect, const SDL2pp::Color& color) {

    renderer_.SetDrawColor(color);
    renderer_.FillRect(rect);
}

SDL2pp::Color SdlContext::toSdlColor(const world::Color& color) const {
    return SDL2pp::Color(static_cast<Uint8>(color.r), static_cast<Uint8>(color.g),
                         static_cast<Uint8>(color.b), static_cast<Uint8>(color.a));
}

void SdlContext::fillRectMultiply(const SDL2pp::Rect& rect, const SDL2pp::Color& color) {
    renderer_.SetDrawBlendMode(SDL_BLENDMODE_MOD);
    renderer_.SetDrawColor(color);
    renderer_.FillRect(rect);
    renderer_.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
}

void SdlContext::present() { renderer_.Present(); }

void SdlContext::startTextInput() { SDL_StartTextInput(); }

void SdlContext::stopTextInput() { SDL_StopTextInput(); }

int SdlContext::width() const { return window_.GetSize().x; }

int SdlContext::height() const { return window_.GetSize().y; }

SDL2pp::Texture SdlContext::createTexture(const std::string& path) {
    return SDL2pp::Texture(renderer_, path);
}

std::optional<SDL2pp::Texture> SdlContext::tryLoadTexture(const std::string& path) {
    if (path.empty()) {
        return std::nullopt;
    }
    try {
        return createTexture(path);
    } catch (const std::exception& error) {
        // Textura opcional: el popup se dibuja sin ella, pero se avisa.
        Logger().warning(error.what());
        return std::nullopt;
    }
}

SDL2pp::Texture SdlContext::createTexture(SDL2pp::Surface& surface) {
    return SDL2pp::Texture(renderer_, surface);
}

SDL2pp::Texture SdlContext::createStreamingTexture(int width, int height, Uint32 format) {
    return SDL2pp::Texture(renderer_, format, SDL_TEXTUREACCESS_STREAMING, width, height);
}

void SdlContext::drawSurface(SDL2pp::Surface& surface, const SDL2pp::Rect& dest) {
    SDL2pp::Texture texture(renderer_, surface);
    renderer_.Copy(texture, SDL2pp::NullOpt, dest);
}

void SdlContext::drawTexture(SDL2pp::Texture& texture, const SDL2pp::Rect& src,
                             const SDL2pp::Rect& dest, Flip flip, double angle,
                             SDL2pp::Optional<SDL2pp::Point> center) {
    if (flip == Flip::None && angle == 0.0) {
        renderer_.Copy(texture, src, dest);
        return;
    }
    const SDL_RendererFlip sdlFlip = (flip == Flip::None) ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
    // center = NullOpt → SDL rota sobre el centro del dest; si viene un
    // punto, rota sobre ese punto (pivote del mango de la herramienta).
    renderer_.Copy(texture, src, dest, angle, center, sdlFlip);
}

}  // namespace sdl
