#include "world/CursorTomlReader.h"

#include <array>

#include "world/ConfigError.h"
#include "world/CursorKeys.h"
#include "world/SpriteVisual.h"

namespace world {

using tomlcfg::TomlDocument;

CursorTomlReader::CursorTomlReader(const TomlDocument& doc):
        doc_(doc),
        cursorBindings_{{
                {CursorKind::Normal, "normal", true},
                {CursorKind::Interactive, "interactive", true},
                {CursorKind::Gift, "gift", false},
                {CursorKind::Grab, "grab", false},
        }} {}

CursorCatalog CursorTomlReader::read() const {
    CursorCatalog catalog;

    // Cada variante es un sprite completo (sheet/cell/at[/drawn]) que
    // lee el parser compartido; pueden venir de hojas distintas.
    for (const CursorBinding& binding: cursorBindings_) {
        if (!binding.required && !doc_.hasKey(binding.tableKey)) {
            continue;
        }
        catalog.visuals.emplace(binding.kind, SpriteVisual(doc_, binding.tableKey, kCursorAt));
    }

    // Hotspot: punto del sprite (en px) que se alinea con el puntero.
    const std::string hotspotPath = std::string(kCursor) + "." + kCursorHotspot;
    const std::array<int, 2> hotspot = doc_.getIntArray<2>(hotspotPath);
    if (hotspot[0] < 0 || hotspot[1] < 0) {
        throw ConfigError(ConfigErrorKind::InvalidValue, hotspotPath);
    }
    catalog.hotspot = PixelPoint{hotspot[0], hotspot[1]};
    return catalog;
}

}  // namespace world
