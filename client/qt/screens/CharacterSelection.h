#pragma once

#include <string>

#include "common/model/draft/CharacterAppearance.h"

// Lo que eligió el usuario en el lobby para armar la sesión de juego.
struct CharacterSelection {
    std::string characterName;
    std::string gameName;
    std::string worldName;
    CharacterAppearance appearance;
};
