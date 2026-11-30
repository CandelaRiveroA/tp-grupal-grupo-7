#pragma once

namespace game {

// Período entre cues ambientales de una misma entidad, en ticks del loop
// (~60 FPS: 20-45 s). El rango es largo a propósito: con varios animales
// suenan seguido sin amontonarse ni sincronizarse entre sí.
constexpr int kMinAmbientSoundPeriodTicks = 1200;
constexpr int kMaxAmbientSoundPeriodTicks = 2700;

// Semilla fija: el patrón es estable entre ejecuciones y testeable.
constexpr unsigned int kAmbientSoundSeed = 20261129;

}  // namespace game
