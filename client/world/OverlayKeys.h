#pragma once

namespace world {

// Claves de overlay.toml: los datos del CLIENTE que completan el mundo
// del editor. Los elementos extra y las hojas usan las claves de
// SceneKeys.h (misma sintaxis que scenes.toml).
constexpr const char* kKeyOverlayWorld = "world";
constexpr const char* kKeyOverlayScale = "scale";

// [decorations."tileset:col,row"]: la clave es el tile de origen de la
// decoración tal como lo guarda el editor.
constexpr const char* kKeyOverlayDecorations = "decorations";
constexpr const char* kKeyOverlayNightTile = "night_tile";

// [decorations."..."] enter = { rows = [a, b], facing = "right",
// marker = "bed" }: la celda sale del marker (default "bed").
constexpr const char* kKeyOverlayEnterMarker = "marker";
constexpr const char* kDefaultEnterMarker = "bed";

// [markers.<kind>] npc = "<id>": el NPC que se ubica en ese marker.
constexpr const char* kKeyOverlayMarkers = "markers";
constexpr const char* kKeyOverlayNpc = "npc";

// [roles.<role>] action = "popup" | "enter_map", target = "<id>".
constexpr const char* kKeyOverlayRoles = "roles";
constexpr const char* kKeyOverlayAction = "action";
constexpr const char* kKeyOverlayTarget = "target";
constexpr const char* kActionPopup = "popup";
constexpr const char* kActionEnterMap = "enter_map";

constexpr const char* kKeyOverlayWindows = "windows";
constexpr const char* kKeyOverlayWindowDay = "day";
constexpr const char* kKeyOverlayWindowNight = "night";
constexpr const char* kKeyOverlayWindowTileset = "tileset";

// [[maps.<id>.elements]]: decoraciones iniciales de un mapa.
constexpr const char* kKeyOverlayMaps = "maps";

}  // namespace world
