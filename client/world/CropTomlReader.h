#pragma once

#include <array>
#include <string>
#include <vector>

#include "toml/TomlDocument.h"
#include "world/CropCatalog.h"
#include "world/TomlPath.h"

namespace world {

// Traduce crops.toml a un CropCatalog (datos puros).
// Mismo patrón que ResourceTomlReader / InventoryTomlReader: clase
// propia, métodos de instancia, claves como constantes (en el .cpp), sin
// funciones libres ni helpers static.
class CropTomlReader {
public:
    explicit CropTomlReader(const tomlcfg::TomlDocument& doc);

    CropCatalog read() const;

private:
    // Orden de las calidades en el array del TOML (base -> perfecta).
    // Tabla, no switch (convención §4).
    std::array<CropQuality, 5> qualityOrder() const;

    SpriteVisual readSprite(const std::string& sheet, int cellWidth, int cellHeight,
                            const std::string& cellPath) const;

    std::vector<SpriteVisual> readStages(const std::string& sheet, int cellWidth, int cellHeight,
                                         const std::string& path) const;

    CropDefinition readCrop(const std::string& base, const std::string& sheet, int cellWidth,
                            int cellHeight) const;

    const tomlcfg::TomlDocument& doc_;
    // Paths de clave y validación de enteros (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
