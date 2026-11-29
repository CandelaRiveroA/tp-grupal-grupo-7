#pragma once

namespace world {


constexpr const char* kDrawModeSingle = "single";
constexpr const char* kDrawModeTile = "tile";
constexpr const char* kDrawModeHorizontalStrip = "horizontal_strip";

constexpr const char* kKeyTilesets = "tilesets";
constexpr const char* kKeyRooms = "rooms";

constexpr const char* kKeyImage = "image";
constexpr const char* kKeyCell = "cell";

constexpr const char* kKeyFloorColor = "floor_color";
constexpr const char* kKeyGrid = "grid";
constexpr const char* kKeyScale = "scale";
constexpr const char* kKeyElements = "elements";
constexpr const char* kKeySounds = "sounds";

// Poblaciones de la sala (OPCIONAL): qué puebla la fuente de estado.
constexpr const char* kKeySpawns = "spawns";
constexpr const char* kKeySpawnAnimals = "animals";
constexpr const char* kKeySpawnMinerals = "minerals";

constexpr const char* kKeyTileset = "tileset";
// La pieza del elemento: `region` (bloque contiguo de la hoja) o
// `piece` + `cells` (composición explícita, celda por celda).
constexpr const char* kKeyRegion = "region";
constexpr const char* kKeyPiece = "piece";
constexpr const char* kKeyCells = "cells";
constexpr const char* kKeyAt = "at";
constexpr const char* kKeySpan = "span";
constexpr const char* kKeyDraw = "draw";

// Elemento "entrable" (OPCIONAL, subtabla): el jugador puede meterse y
// las filas indicadas de la pieza se dibujan encima de las entidades.
constexpr const char* kKeyEnter = "enter";
constexpr const char* kKeyEnterRows = "rows";
constexpr const char* kKeyEnterLie = "lie";
constexpr const char* kKeyEnterFacing = "facing";

// Momento del día en el que se dibuja el elemento (OPCIONAL): sin la
// key el elemento se dibuja en cualquier momento.
constexpr const char* kKeyWhen = "when";
// Valores que admite `when` (diccionario, no switch).
constexpr const char* kTimeOfDayDay = "day";
constexpr const char* kTimeOfDayNight = "night";

constexpr const char* kKeyMode = "mode";
constexpr const char* kKeyScaleX = "scale_x";
constexpr const char* kKeyScaleY = "scale_y";

}
