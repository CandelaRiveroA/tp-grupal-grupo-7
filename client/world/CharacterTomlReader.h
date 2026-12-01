#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "toml/TomlDocument.h"
#include "world/ActionNames.h"
#include "world/CharacterAppearance.h"
#include "world/CharacterCatalog.h"
#include "world/CreatureCatalog.h"
#include "world/CreatureKindNames.h"
#include "world/TomlPath.h"

namespace world {

class CharacterTomlReader {
public:
    explicit CharacterTomlReader(const tomlcfg::TomlDocument& doc);

    CharacterCatalog readCatalog() const;

    void mergeInto(CharacterCatalog& catalog) const;

private:
    LayerFrame readLayer(const std::string& posePath, std::size_t layerIdx) const;

    Pose readPose(const std::string& posePath) const;

    std::vector<Pose> readFrames(const std::string& framesPath) const;

    ActionData readAction(const std::string& actionPath, int defaultFrameTicks) const;

    void applyFramesFrom(std::map<ActionKind, ActionData>& actions, ActionKind kind,
                         const std::string& refName, const std::string& actionPath) const;

    bool readReverse(const std::string& actionPath) const;

    std::map<ActionKind, ActionData> readActions(const std::string& dirBase,
                                                 int defaultFrameTicks) const;

    DirectionAppearance readDirection(const std::string& dirBase, int defaultFrameTicks) const;

    CharacterCatalog::CreatureEntry readCreature(const std::string& base) const;

    MoveCadence readCadence(const std::string& base) const;

    HoldPresentation readHold(const std::string& base) const;

    std::array<DirectionAppearance, 4> readDirections(const std::string& base,
                                                      const MoveCadence& cadence) const;

    const tomlcfg::TomlDocument& doc_;

    ActionNames actionNames_;
    CreatureKindNames creatureNames_;

    TomlPath path_;
};

}  // namespace world
