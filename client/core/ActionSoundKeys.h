#pragma once

namespace core {

// Claves de audio/actions.toml (ActionSoundTomlReader).
constexpr const char* kKeyActionSound = "action_sound";
constexpr const char* kKeyActionSoundCreature = "creature";
constexpr const char* kKeyActionSoundAction = "action";
constexpr const char* kKeyActionSoundSound = "sound";
constexpr const char* kKeyActionSoundMoment = "moment";

// Valores del momento. Sin la clave, el sonido suena al empezar.
constexpr const char* kActionMomentStart = "start";
constexpr const char* kActionMomentLastFrame = "last_frame";

}  // namespace core
