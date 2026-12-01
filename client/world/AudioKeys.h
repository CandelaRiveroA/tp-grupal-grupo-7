#pragma once

namespace world {

constexpr const char* kKeyAmbiencePeriods = "periods";
constexpr const char* kKeyAmbiences = "ambiences";
constexpr const char* kKeyAmbienceOverlays = "overlays";
constexpr const char* kKeyAmbienceId = "id";
constexpr const char* kKeyAmbienceFrom = "from";
constexpr const char* kKeyAmbienceTo = "to";
constexpr const char* kKeyAmbienceTracks = "tracks";
constexpr const char* kKeyAmbienceDefault = "default";
constexpr const char* kKeyAmbienceFile = "file";

// audio/sounds.toml: [[sound]] id, file, category.
constexpr const char* kKeySound = "sound";
constexpr const char* kKeySoundId = "id";
constexpr const char* kKeySoundFile = "file";
constexpr const char* kKeySoundCategory = "category";

constexpr const char* kKeyMapIds = "maps";
constexpr const char* kKeyMapPrefixes = "prefixes";

constexpr const char* kKeyUnlitMaps = "unlit";

constexpr const char* kKeyObtainedSounds = "sounds";
constexpr const char* kKeyObtainedSound = "sound";
constexpr const char* kKeyObtainedContents = "contents";

constexpr int kHoursPerDay = 24;

}  // namespace world
