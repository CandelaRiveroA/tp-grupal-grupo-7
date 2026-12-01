#pragma once

#include <optional>
#include <string>
#include <vector>

#include "common/model/draft/SaveSummary.h"

// Busca, entre los guardados de un usuario, el personaje que ya tiene en una partida.
// El servidor pone primero al personaje del usuario, así que es el primer jugador.
class SavedCharacterFinder {
public:
    std::optional<SavePlayer> find(const std::vector<SaveSummary>& saves,
                                   const std::string& code) const;
};
