#include "sdl/audio/AmbienceAudio.h"

namespace sdl {

AmbienceAudio::AmbienceAudio(core::AmbienceMusic& music, AudioPlayer& effects):
        music_(music), effects_(effects) {}

void AmbienceAudio::playMusic(const std::string& file) { music_.playFile(file); }

void AmbienceAudio::stopMusic() { music_.stop(); }

void AmbienceAudio::startOverlay(const std::string& file) { effects_.playLoop(file); }

void AmbienceAudio::stopOverlay(const std::string& file) { effects_.stopLoop(file); }

}  // namespace sdl
