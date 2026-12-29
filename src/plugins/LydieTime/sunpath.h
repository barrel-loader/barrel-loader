// Recorrido del sol y la luna de Lydie & Suelle, acomodado al rumbo de cada
// mapa de Firis. Sin dependencias del juego, para poder probarlo aparte
// (tests/sunpath.cpp).
#pragma once
#include <algorithm>
#include <cmath>

namespace sunpath {

constexpr float kPi = 3.14159265f;
constexpr float kDeg = kPi / 180.0f;

// Lydie inclina el recorrido 40 grados: esa es la altura máxima.
constexpr float kTilt = 40.0f;
// Más abajo que esto la luz no baja (en Lydie llega a alumbrar desde abajo del
// suelo entre que se mete el sol y sale la luna; aquí solo se queda rasante).
constexpr float kMinPitch = 8.0f;

// Horas en que sale y se mete cada uno, de Lydie.
constexpr float kSunrise = 5.5f, kSunset = 19.5f, kMoonrise = 20.5f, kMoonset = 4.5f;

struct Light {
  float yaw;        // grados, como en los datos de Firis (el sol está hacia allá)
  float pitch;      // grados sobre el horizonte, ya con el mínimo
  float elevation;  // altura real del recorrido; decide cuánta sombra hay
};

inline float Wrap(float deg) {
  deg = std::fmod(deg + 180.0f, 360.0f);
  if (deg < 0) deg += 360.0f;
  return deg - 180.0f;
}

// Arco de este a oeste, t de 0 a 1, con el punto más alto hacia `center`.
inline Light Arc(float t, float center) {
  const float a = kPi * t;
  const float x = std::cos(a);
  const float y = std::sin(a) * std::sin(kTilt * kDeg);
  const float z = std::sin(a) * std::cos(kTilt * kDeg);
  const float elev = std::asin(std::clamp(y, -1.0f, 1.0f)) / kDeg;
  return {Wrap(center + std::atan2(x, z) / kDeg), (std::max)(elev, kMinPitch), elev};
}

// hour: [0, 24). noon/moon: rumbo del punto más alto del sol y de la luna.
inline Light At(float hour, float noon, float moon) {
  if (hour >= kSunrise && hour < kSunset) return Arc((hour - kSunrise) / (kSunset - kSunrise), noon);
  if (hour >= kMoonrise || hour < kMoonset) {
    const float h = hour < kMoonset ? hour + 24.0f : hour;
    return Arc((h - kMoonrise) / (24.0f + kMoonset - kMoonrise), moon);
  }
  // La hora entre uno y otro: la luz pasa rasante, sin sombras, al siguiente.
  const bool dusk = hour >= kSunset;
  const float from = dusk ? noon - 90.0f : moon - 90.0f;
  const float to = dusk ? moon + 90.0f : noon + 90.0f;
  const float t = dusk ? hour - kSunset : hour - kMoonset;
  return {Wrap(from + Wrap(to - from) * t), kMinPitch, 0.0f};
}

// 0 = sombra completa, 1 = sin sombra (entre 15 y 8 grados se desvanece).
inline float ShadowFade(float elevation) {
  if (elevation < 8.0f) return 1.0f;
  if (elevation < 15.0f) return 1.0f - (elevation - 8.0f) / 7.0f;
  return 0.0f;
}

// Dirección en que viaja la luz (la misma cuenta que hace el juego).
inline void Direction(float yaw, float pitch, float out[3]) {
  const float cy = std::cos(yaw * kDeg), sy = std::sin(yaw * kDeg);
  const float cp = std::cos(pitch * kDeg), sp = std::sin(pitch * kDeg);
  out[0] = -sy * cp;
  out[1] = -sp;
  out[2] = -cy * cp;
}

}  // namespace sunpath
