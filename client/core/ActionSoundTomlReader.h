#pragma once

#include "core/ActionSoundTable.h"
#include "toml/TomlDocument.h"

namespace core {

// Traduce audio/actions.toml ([[action_sound]] con creature, action, sound
// y moment opcional) a una ActionSoundTable. Un nombre desconocido o un par
// (criatura, acción) repetido es un ConfigError con el path de la entrada.
class ActionSoundTomlReader {
public:
    explicit ActionSoundTomlReader(const tomlcfg::TomlDocument& doc);

    ActionSoundTable read() const;

private:
    const tomlcfg::TomlDocument& doc_;
};

}  // namespace core
