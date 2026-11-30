#pragma once

#include "world/ChatLayout.h"
#include "world/ConfigLoader.h"
#include "world/ChatTomlReader.h"

namespace world {

// Carga ui/chatbox.toml en un ChatLayout; lanza ConfigError si es inválido.
using ChatConfigLoader = ConfigLoader<ChatTomlReader>;

}  // namespace world
