// Lo que comparten suellegun.cpp y leap.cpp: leer la memoria del juego y las cuentas.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sg {

template <class T>
T Rd(const void* p, size_t off) {
  T v;
  std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v);
  return v;
}
template <class T>
void Wr(uint8_t* p, size_t off, T v) {
  std::memcpy(p + off, &v, sizeof v);
}

struct V3 {
  float x = 0, y = 0, z = 0;
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Len(V3 a) { return std::sqrt(Dot(a, a)); }
inline V3 Lerp(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 Vec(const float* p) { return {p[0], p[1], p[2]}; }
inline void Put(float* p, V3 v) { p[0] = v.x, p[1] = v.y, p[2] = v.z; }

constexpr float kPi = 3.14159265f;
inline float WrapAngle(float a) { return std::remainder(a, 2 * kPi); }

// Personaje del campo.
constexpr size_t kChrModel = 0x10, kChrBrain = 0x18;
constexpr size_t kVtSetYaw = 15;
using SetYaw_t = void (*)(uint8_t* chr, float yaw);

// Controlador de animación del modelo (ver AnimViewer).
constexpr size_t kMc = 0x18, kMcTime = 0x0C, kMcSpeed = 0x18, kMcId = 0x20, kMcDiv = 0x24, kMcLoop = 0x28, kMcEnded = 0x29,
                 kMcMotions = 0x78;

// Datos de una animación ya cargada, o null.
inline uint8_t* MotionData(const uint8_t* mc, int id) {
  const uint8_t* head = Rd<uint8_t*>(mc, kMcMotions);  // std::map
  if (!head) return nullptr;
  const int key = static_cast<int>(static_cast<uint32_t>(Rd<int>(mc, kMcDiv)) << 16 | static_cast<uint32_t>(id));
  for (const uint8_t* n = Rd<uint8_t*>(head, 8); n && !n[0x19];) {
    const int k = Rd<int>(n, 0x20);
    if (k == key) return Rd<uint8_t*>(n, 0x28 + 0x18);
    n = Rd<uint8_t*>(n, k < key ? 0x10 : 0);
  }
  return nullptr;
}

// La posición (0x50) y el giro (0x60) del modelo están en su clase base virtual.
inline int VirtualBase(const uint8_t* m) { return Rd<int>(Rd<uint8_t*>(m, 8), 4); }
inline float* ModelVec(uint8_t* model, size_t off) { return reinterpret_cast<float*>(model + VirtualBase(model) + off); }

// Efecto (<Ef>) de una acción de action_dope_list.xml, que el juego tiene en memoria.
constexpr size_t kActEfs = 0x28, kEfSize = 0xC0, kEfStart = 8, kEfPos = 0x10, kEfScale = 0x30, kEfActive = 0xB8;

// Apaga los efectos de una acción mientras vive, menos los que salen entre dos
// cuadros; al final los regresa. El juego arma su lista al poner la animación y deja
// fuera los apagados, así que basta con que viva durante esa llamada.
struct MutedEffects {
  uint8_t* ef[32] = {};
  uint8_t was[32] = {};
  int count = 0;
  explicit MutedEffects(uint8_t* act, float keepFrom = 1, float keepTo = 0) {
    if (!act) return;
    uint8_t* end = Rd<uint8_t*>(act, kActEfs + 8);
    for (uint8_t* e = Rd<uint8_t*>(act, kActEfs); e && e < end && count < 32; e += kEfSize) {
      const auto start = static_cast<float>(Rd<int>(e, kEfStart));
      if (start >= keepFrom && start <= keepTo) continue;
      ef[count] = e;
      was[count++] = e[kEfActive];
      e[kEfActive] = 0;
    }
  }
  ~MutedEffects() {
    for (int i = 0; i < count; ++i) ef[i][kEfActive] = was[i];
  }
  MutedEffects(const MutedEffects&) = delete;
  MutedEffects& operator=(const MutedEffects&) = delete;
};

}  // namespace sg
