#pragma once

#include <map>
#include <string>

#include "world/AnchorLayout.h"
#include "world/HudOverlayCatalog.h"

namespace tomlcfg {
class TomlDocument;
}

namespace world {

class HudOverlayTomlReader {
public:
    explicit HudOverlayTomlReader(const tomlcfg::TomlDocument& doc);

    HudOverlayCatalog read() const;

private:
    HudOverlay readOverlay(const tomlcfg::TomlDocument& overlayDoc) const;

    HudLabel readLabel(const tomlcfg::TomlDocument& labelDoc) const;
    HudTokenFormat readToken(const tomlcfg::TomlDocument& tokenDoc) const;

    HudSlots readSlots(const tomlcfg::TomlDocument& slotsDoc, int boxWidth) const;

    SheetRegion readRegion(const tomlcfg::TomlDocument& overlayDoc) const;

    HudFill readFill(const tomlcfg::TomlDocument& fillDoc, const HudOverlay& overlay) const;

    void readAlpha(const tomlcfg::TomlDocument& overlayDoc, HudOverlay& overlay) const;
    Color readColor(const tomlcfg::TomlDocument& overlayDoc) const;

    std::map<std::string, BlendMode> blendNames() const;
    BlendMode readBlend(const tomlcfg::TomlDocument& overlayDoc) const;

    Anchor readAnchor(const tomlcfg::TomlDocument& overlayDoc) const;

    const tomlcfg::TomlDocument& doc_;
};

}  // namespace world
