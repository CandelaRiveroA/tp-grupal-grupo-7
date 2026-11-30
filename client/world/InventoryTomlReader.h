#pragma once

#include <string>

#include "toml/TomlDocument.h"
#include "world/InventoryLayout.h"
#include "world/TomlPath.h"

namespace world {

class InventoryTomlReader {
public:
    explicit InventoryTomlReader(const tomlcfg::TomlDocument& doc);

    InventoryLayout read() const;

private:
    // La barra solo admite "bottom_center": cualquier otro valor es un
    // error de configuración (outerBox siempre ancla abajo-centro).
    void requireBottomCenterAnchor(const std::string& anchor) const;

    void readFrame(const std::string& section, world::FrameCells& frame) const;

    SheetCell readCell(const std::string& key) const;

    void readItems(world::InventoryLayout& layout) const;

    void readTrash(world::InventoryLayout& layout) const;

    void readSlotLabel(world::InventoryLayout& layout) const;

    const tomlcfg::TomlDocument& doc_;
    // Paths de clave (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
