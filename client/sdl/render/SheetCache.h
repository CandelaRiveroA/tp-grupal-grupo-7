#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "sdl/render/SpriteSheet.h"

namespace sdl {

class SdlContext;

class SheetCache {
public:
    explicit SheetCache(SdlContext& context);

    SpriteSheet& sheet(const std::string& key, const std::string& image, int cellWidth,
                       int cellHeight);

    // El caso común: la clave es el nombre de la imagen y el archivo se
    // resuelve contra la carpeta de assets (core::assetPath).
    SpriteSheet& sheetOf(const std::string& image, int cellWidth, int cellHeight);

private:
    SdlContext& context_;

    std::unordered_map<std::string, std::unique_ptr<SpriteSheet>> sheets_;
};

}  // namespace sdl
