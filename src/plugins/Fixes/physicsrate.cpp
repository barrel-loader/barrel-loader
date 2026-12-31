// Los personajes de Firis y de Lydie & Suelle traen dos simulaciones, las dos
// hechas para 30 cuadros por segundo:
//
//   Cadenas de huesos (.swg: mechones, listones, colas). El solucionador da un
//   paso por cuadro y no usa el tiempo: lo que se frena y lo que cede es por
//   paso, así que a 60 o a 97 FPS da el doble o el triple de pasos por segundo.
//   Con el código real de Lydie, un pelo que a 30 FPS se separa 8 grados de su
//   lugar se separa 36 a 97. Además el viento guarda trunc((dt + 0.001) * 60)
//   muestras por cuadro: 2 a 30 FPS, 1 a 60 y ninguna arriba de 64.
//
//   Tela (faldas, vestidos, capas). Por dentro va a 120 Hz, pero el jalón del
//   cuerpo es (cambio de velocidad en el cuadro) / dt, con un tope, y solo dura
//   los pasos de ese cuadro. A 30 FPS un giro empuja la falda durante 33 ms; a 97
//   el mismo tope dura 10 ms, y por eso la falda casi no se levanta.
//
// Lo que se hace: las dos dan 30 pasos por segundo, parejos. Como casi nunca caen
// justo en un cuadro, el cuerpo se pone donde iba en ese momento (entre el cuadro
// anterior y este), se da el paso y se regresa a su lugar. Medir de cuadro a
// cuadro no basta: con pasos disparejos el pelo tiembla. Lo que se ve recorre el
// camino hasta el último paso, pegado al cuerpo, y llega justo antes del que
// sigue. A 30 FPS o menos cada cuadro trae su paso y es el código del juego.
//
// El juego regresa la tela de golpe a su pose de reposo si el cuerpo acelera más de
// 10,800 unidades/s² o gira con más de 565 rad/s²; basta un salto o dar la vuelta.
// Se queda así: la tela casi no choca con el cuerpo, y sin ese reinicio un jalón
// fuerte mete la falda en el cuerpo y la tuerce (se probó el 29/12/2026: de 3% a 27%
// de los cuadros). Lo que cambia es que ahora reinicia lo mismo que a 30 FPS: antes,
// a más FPS, reiniciaba en casi todos los cuadros.
//
// Todo lo que no es un cuadro normal pasa tal cual y empieza de nuevo: pausa
// (dt 0), reinicios, cambio de traje o de zona, o cualquier otra cosa que haya
// movido la tela. Se nota comparando la memoria con lo último que se dejó ahí.
//
// Sophie no trae ninguna de las dos: sus modelos no tienen esos datos y su exe
// no llama a la tela ni tiene las cadenas. Su pelo y su ropa vienen en las
// animaciones, así que ahí no hay nada que corregir.
#include "physicsrate.h"

#include <windows.h>

#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

#include <MinHook.h>

#include "aob.h"

namespace physicsrate {
namespace {

using Log_t = void (*)(const char*, ...);
Log_t g_log = nullptr;
#define LOG(...) g_log(__VA_ARGS__)

constexpr float kStep = 1.0f / 30;
constexpr float kWhole = 0.030f;   // de aquí para arriba, un paso por cuadro como el juego
constexpr float kPaused = 0.0011f;  // con dt 0 el juego manda 0.001
constexpr ULONGLONG kForgetMs = 10000;

using Swing_t = void(__fastcall*)(uint8_t* mgr, float dt, bool reset);
using Wind_t = void(__fastcall*)(uint8_t* mgr, const float* wind, float dt, bool keepSign);
using Substeps_t = void(__fastcall*)(uint8_t* body, float dt, float step, bool reset);
using Cloth_t = void(__fastcall*)(uint8_t* mgr, float dt);
using Anchors_t = void(__fastcall*)(uint8_t* obj, float* out, void* scratch, void* palettes);

uint8_t *g_swingAt = nullptr, *g_windAt = nullptr, *g_substepsAt = nullptr, *g_clothAt = nullptr;
uint8_t *g_swingFrom = nullptr, *g_substepsFrom = nullptr;  // a dónde regresa la llamada de cada cuadro
Swing_t g_origSwing = nullptr;
Wind_t g_origWind = nullptr;
Substeps_t g_origSubsteps = nullptr;
Cloth_t g_origCloth = nullptr;
Anchors_t g_clothAnchors = nullptr, g_capeAnchors = nullptr;
uint32_t g_bodySwing = 0;  // cuerpo -> administrador de cadenas
uint32_t g_bodySpeed = 0;  // cuerpo -> qué tan rápido va su tiempo
constexpr size_t kBodyTime = 0x10;  // cuerpo -> lo que duró el cuadro

template <class T>
T Rd(const uint8_t* p, size_t off) {
  T v;
  std::memcpy(&v, p + off, sizeof v);
  return v;
}

// Una sola línea en el log, ya con el juego andando: si de veras lleva el ritmo.
struct Tally {
  std::atomic<uint32_t> frames{0}, steps{0};
  void Count(bool step, const char* what) {
    if (step) steps.fetch_add(1, std::memory_order_relaxed);
    if (frames.fetch_add(1, std::memory_order_relaxed) + 1 == 20000)
      LOG("Fixes: ropa y pelo: %s: %u pasos en 20000 cuadros de personaje", what, steps.load());
  }
};
Tally g_swingTally, g_clothTally;

// ---- Cuándo toca paso ----

class Clock {
 public:
  enum Kind { kPass, kStepNow, kBetween };

  void Restart() { ready_ = false; }

  // kPass: que el juego haga lo suyo, con `time`. kStepNow: un paso entero, con el
  // cuerpo a `at` del camino entre el cuadro anterior (0) y este (1). `blend`: qué
  // tanto de lo que falta se recorre en este cuadro.
  Kind Next(float dt, float* time, float* at, float* blend) {
    const bool frame = dt > kPaused;
    if (frame) usual_ += ((std::min)(dt, 0.1f) - usual_) * 0.125f;
    // Con el límite a 30, un cuadro corto suelto no cambia nada.
    if (!ready_ || !frame || dt >= kWhole || usual_ >= kWhole) {
      *time = ready_ ? since_ + dt : dt;
      ready_ = frame;
      since_ = left_ = 0;
      return kPass;
    }
    since_ += dt;
    Kind kind = kBetween;
    if (since_ >= kStep - kExact) {
      kind = kStepNow;
      since_ = (std::max)(since_ - kStep, 0.0f);
      *time = kStep;
      *at = 1 - since_ / dt;
      left_ = dt * (std::max)(1.0f, std::ceil((kStep - kExact - since_) / dt));
    }
    *blend = left_ > dt * 1.01f ? dt / left_ : 1.0f;
    left_ -= dt;
    return kind;
  }

 private:
  static constexpr float kExact = 0.00005f;
  bool ready_ = false;
  float usual_ = kStep, since_ = 0, left_ = 0;
};

// ---- Matrices (vectores fila, como el juego) ----

struct Mat {
  float m[4][4];
};

Mat Mul(const Mat& a, const Mat& b) {
  Mat r;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j)
      r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
  return r;
}

bool Finite(const Mat& a) {
  float sum = 0;
  for (const auto& row : a.m)
    for (float v : row) sum += v * 0;
  return sum == 0;
}

bool Invert(const Mat& a, Mat* out) {
  const auto& m = a.m;
  const float c0 = m[1][1] * m[2][2] - m[1][2] * m[2][1], c1 = m[1][2] * m[2][0] - m[1][0] * m[2][2],
              c2 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
  const float det = m[0][0] * c0 + m[0][1] * c1 + m[0][2] * c2;
  if (!(std::fabs(det) > 1e-12f)) return false;
  const float k = 1 / det;
  Mat r{};
  r.m[0][0] = c0 * k, r.m[1][0] = c1 * k, r.m[2][0] = c2 * k;
  r.m[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * k;
  r.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * k;
  r.m[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * k;
  r.m[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * k;
  r.m[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * k;
  r.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * k;
  for (int j = 0; j < 3; ++j) r.m[3][j] = -(m[3][0] * r.m[0][j] + m[3][1] * r.m[1][j] + m[3][2] * r.m[2][j]);
  r.m[3][3] = 1;
  *out = r;
  return true;
}

struct Quat {
  float x, y, z, w;
};

Quat Rotation(const Mat& a, const float len[3]) {
  float r[3][3];
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) r[i][j] = a.m[i][j] / len[i];
  Quat q;
  const float t = r[0][0] + r[1][1] + r[2][2];
  if (t > 0) {
    const float s = std::sqrt(t + 1) * 2;
    q = {(r[1][2] - r[2][1]) / s, (r[2][0] - r[0][2]) / s, (r[0][1] - r[1][0]) / s, s / 4};
  } else if (r[0][0] > r[1][1] && r[0][0] > r[2][2]) {
    const float s = std::sqrt((std::max)(1 + r[0][0] - r[1][1] - r[2][2], 1e-9f)) * 2;
    q = {s / 4, (r[0][1] + r[1][0]) / s, (r[2][0] + r[0][2]) / s, (r[1][2] - r[2][1]) / s};
  } else if (r[1][1] > r[2][2]) {
    const float s = std::sqrt((std::max)(1 + r[1][1] - r[0][0] - r[2][2], 1e-9f)) * 2;
    q = {(r[0][1] + r[1][0]) / s, s / 4, (r[1][2] + r[2][1]) / s, (r[2][0] - r[0][2]) / s};
  } else {
    const float s = std::sqrt((std::max)(1 + r[2][2] - r[0][0] - r[1][1], 1e-9f)) * 2;
    q = {(r[2][0] + r[0][2]) / s, (r[1][2] + r[2][1]) / s, s / 4, (r[0][1] - r[1][0]) / s};
  }
  return q;
}

// De `a` hacia `b`: giro, tamaño y posición por separado, para que no se encoja.
Mat Blend(const Mat& a, const Mat& b, float t) {
  if (t >= 1) return b;
  float la[3], lb[3];
  for (int i = 0; i < 3; ++i) {
    la[i] = std::sqrt(a.m[i][0] * a.m[i][0] + a.m[i][1] * a.m[i][1] + a.m[i][2] * a.m[i][2]);
    lb[i] = std::sqrt(b.m[i][0] * b.m[i][0] + b.m[i][1] * b.m[i][1] + b.m[i][2] * b.m[i][2]);
    if (!(la[i] > 1e-6f) || !(lb[i] > 1e-6f)) return b;
  }
  const Quat p = Rotation(a, la);
  Quat q = Rotation(b, lb);
  if (p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w < 0) q = {-q.x, -q.y, -q.z, -q.w};
  q = {p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, p.z + (q.z - p.z) * t, p.w + (q.w - p.w) * t};
  const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!(n > 1e-6f)) return b;
  q = {q.x / n, q.y / n, q.z / n, q.w / n};
  Mat r = b;
  const float rot[3][3] = {
      {1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.z * q.w), 2 * (q.x * q.z - q.y * q.w)},
      {2 * (q.x * q.y - q.z * q.w), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.x * q.w)},
      {2 * (q.x * q.z + q.y * q.w), 2 * (q.y * q.z - q.x * q.w), 1 - 2 * (q.x * q.x + q.y * q.y)}};
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) r.m[i][j] = rot[i][j] * (la[i] + (lb[i] - la[i]) * t);
  for (int j = 0; j < 3; ++j) r.m[3][j] = a.m[3][j] + (b.m[3][j] - a.m[3][j]) * t;
  return r;
}

// ---- El cuerpo, un momento antes ----

// Un modelo: {índice, esqueleto, huesos, modelo del que cuelga}.
struct Bones {
  Mat* now = nullptr;
  int count = 0;
};

const uint8_t* Joints(const uint8_t* model) {
  const uint8_t* list = Rd<const uint8_t*>(Rd<const uint8_t*>(Rd<const uint8_t*>(model, 8), 0x40), 0x10);
  return Rd<const uint8_t*>(list, Rd<uint32_t>(model, 0) * size_t{8});
}

// La tabla dice qué hueso es cada número; los que no tiene son -1.
Bones AllBones(const uint8_t* model) {
  Bones b;
  if (!model) return b;
  b.now = Rd<Mat*>(model, 0x10);
  const uint8_t* table = Rd<const uint8_t*>(Joints(model), 0);
  const int ids = Rd<int16_t>(table, 6);
  int last = -1;
  for (int i = 0; i < ids; ++i) last = (std::max)(last, int{Rd<int16_t>(table, 0xC + i * size_t{2})});
  b.count = b.now ? last + 1 : 0;
  return b;
}

class Past {
 public:
  // Al empezar el cuadro. false = no es el mismo cuerpo que en el anterior.
  bool Begin(const Bones& b) {
    bones_ = b;
    const bool same = static_cast<int>(before_.size()) == b.count;
    current_.assign(b.now, b.now + b.count);
    return same;
  }

  // Lo que avanzó en este cuadro.
  float Moved() const {
    if (before_.size() != current_.size() || current_.empty()) return 0;
    float sum = 0;
    for (int j = 0; j < 3; ++j) {
      const float d = current_[0].m[3][j] - before_[0].m[3][j];
      sum += d * d;
    }
    return std::sqrt(sum);
  }

  void Place(float at) {
    if (at >= 1 || before_.size() != current_.size() || current_.empty()) return;
    // Lo pusieron en otra parte: no hay camino de por medio.
    if (!(Moved() < kJump)) return;
    for (int i = 0; i < bones_.count; ++i) bones_.now[i] = Between(before_[i], current_[i], at);
    moved_ = true;
  }

  void Back() {
    if (moved_) std::copy(current_.begin(), current_.end(), bones_.now);
    moved_ = false;
  }

  void End() { before_.swap(current_); }

 private:
  static constexpr float kJump = 200;  // unidades en un cuadro; correr son unas 500 por segundo

  // De un cuadro a otro gira poco: basta con que no se encoja.
  static Mat Between(const Mat& a, const Mat& b, float t) {
    Mat r;
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) r.m[i][j] = a.m[i][j] + (b.m[i][j] - a.m[i][j]) * t;
    for (int i = 0; i < 3; ++i) {
      const auto size = [i](const Mat& x) { return x.m[i][0] * x.m[i][0] + x.m[i][1] * x.m[i][1] + x.m[i][2] * x.m[i][2]; };
      const float is = size(r);
      if (!(is > 1e-12f)) return b;
      const float k = std::sqrt((size(a) + (size(b) - size(a)) * t) / is);
      for (int j = 0; j < 3; ++j) r.m[i][j] *= k;
    }
    return r;
  }

  Bones bones_;
  std::vector<Mat> before_, current_;
  bool moved_ = false;
};

// ---- Lo que se recuerda de cada personaje ----

template <class T>
class Book {
 public:
  T& Of(const void* key) {
    const ULONGLONG now = GetTickCount64();
    AcquireSRWLockExclusive(&lock_);
    std::unique_ptr<T>& e = all_[key];
    if (!e) e = std::make_unique<T>();
    e->used = now;
    T& found = *e;
    if (now - swept_ > kForgetMs) {
      swept_ = now;
      for (auto it = all_.begin(); it != all_.end();) it = now - it->second->used > kForgetMs ? all_.erase(it) : std::next(it);
    }
    ReleaseSRWLockExclusive(&lock_);
    return found;
  }

 private:
  SRWLOCK lock_ = SRWLOCK_INIT;
  std::unordered_map<const void*, std::unique_ptr<T>> all_;
  ULONGLONG swept_ = 0;
};

// ---- Cadenas de huesos ----

constexpr size_t kSwingCount = 0x25A8, kChainSize = 0x1E0;
constexpr size_t kChainModel = 0x1B0, kChainBone = 0x1B8, kChainParent = 0x1BC, kChainOn = 0x1C5,
                 kChainOwnParent = 0x1C7;
constexpr size_t kChainState = 0x140, kChainStateSize = 0x40, kChainFresh = 0x1C4;
constexpr int kMaxChains = 512;

struct Chain {
  Mat shown, target;  // respecto al hueso del que cuelga
  uint8_t state[kChainStateSize];
  uint8_t fresh = 0;
  bool on = false;
};

struct Swing {
  ULONGLONG used = 0;
  Clock clock;
  float samples = 0;  // del viento, lo que falta guardar
  const uint8_t* chains = nullptr;
  std::vector<Chain> all;
  Past body, holder;  // el modelo y, si cuelga de otro, ese otro
};
Book<Swing> g_swings;

Mat* Bone(const uint8_t* model, uint32_t id) {
  const uint8_t* set = model + 8;
  if (id >> 31) set = Rd<const uint8_t*>(set, 0x18);
  if (!set) return nullptr;
  const uint8_t* table = Rd<const uint8_t*>(Joints(set), 0);
  const int bone = static_cast<int>(id & 0x7FFFFFFF);
  if (bone >= Rd<int16_t>(table, 6)) return nullptr;
  const int at = Rd<int16_t>(table, 0xC + bone * size_t{2});
  return at < 0 ? nullptr : Rd<Mat*>(set, 0x10) + at;
}

// El hueso de la cadena y el hueso del que cuelga, como los busca el juego.
bool ChainBones(const uint8_t* chain, Mat** bone, const Mat** parent) {
  const uint8_t* model = Rd<const uint8_t*>(chain, kChainModel);
  if (!Rd<uint8_t>(chain, kChainOn) || !model) return false;
  const uint32_t id = Rd<uint32_t>(chain, kChainBone);
  if (id >> 31) return false;
  *bone = Bone(model, id);
  if (!*bone) return false;
  if (Rd<uint8_t>(chain, kChainOwnParent)) {
    *parent = Bone(model, Rd<uint32_t>(chain, kChainParent));
    return *parent != nullptr;
  }
  const uint8_t* joints = Rd<const uint8_t*>(Joints(model + 8), 8);
  Mat* palette = Rd<Mat*>(model, 0x18);
  const int up = Rd<int32_t>(joints, (*bone - palette) * size_t{0x30} + 0xC);
  if (up < 0) return false;
  *parent = palette + up;
  return true;
}

// ¿Son las mismas cadenas y nadie las reinició desde el último paso?
bool SameChains(const Swing& s, const uint8_t* mgr) {
  const int count = Rd<int>(mgr, kSwingCount);
  if (Rd<const uint8_t*>(mgr, 0) != s.chains || count != static_cast<int>(s.all.size())) return false;
  for (int i = 0; i < count; ++i) {
    const uint8_t* chain = s.chains + i * kChainSize;
    if ((Rd<uint8_t>(chain, kChainOn) != 0) != s.all[i].on || Rd<uint8_t>(chain, kChainFresh) != s.all[i].fresh ||
        std::memcmp(chain + kChainState, s.all[i].state, kChainStateSize) != 0)
      return false;
  }
  return true;
}

template <class Run>
void StepSwing(uint8_t* mgr, float dt, bool reset, Run run) {
  const int count = Rd<int>(mgr, kSwingCount);
  if (count <= 0 || count > kMaxChains) {
    run(dt);
    return;
  }
  Swing& s = g_swings.Of(mgr);
  const uint8_t* model = Rd<const uint8_t*>(Rd<const uint8_t*>(mgr, 0), kChainModel);
  if (!model) {
    s.clock.Restart();
    run(dt);
    return;
  }
  const bool same = s.body.Begin(AllBones(model + 8)) & s.holder.Begin(AllBones(Rd<const uint8_t*>(model, 0x20)));
  if (reset || !same || !SameChains(s, mgr)) s.clock.Restart();
  float time = dt, at = 1, blend = 1;
  const Clock::Kind kind = s.clock.Next(dt, &time, &at, &blend);
  if (reset) s.clock.Restart();
  g_swingTally.Count(kind != Clock::kBetween, "cadenas");
  if (kind != Clock::kBetween) {
    s.body.Place(at);
    s.holder.Place(at);
    run(time);
    s.chains = Rd<const uint8_t*>(mgr, 0);
    s.all.resize(Rd<int>(mgr, kSwingCount));
    for (size_t i = 0; i < s.all.size(); ++i) {
      const uint8_t* chain = s.chains + i * kChainSize;
      Chain& c = s.all[i];
      Mat* bone;
      const Mat* parent;
      Mat inverse;
      const bool had = c.on;
      c.on = Rd<uint8_t>(chain, kChainOn) != 0;
      c.fresh = Rd<uint8_t>(chain, kChainFresh);
      std::memcpy(c.state, chain + kChainState, kChainStateSize);
      if (!ChainBones(chain, &bone, &parent) || !Invert(*parent, &inverse)) continue;
      c.target = Mul(*bone, inverse);
      if (kind == Clock::kPass || !had || !Finite(c.shown)) c.shown = c.target;
    }
    s.body.Back();
    s.holder.Back();
  }
  s.body.End();
  s.holder.End();
  if (kind == Clock::kPass) return;
  // En orden: una cadena cuelga de la anterior, ya puesta en su lugar.
  for (size_t i = 0; i < s.all.size(); ++i) {
    Mat* bone;
    const Mat* parent;
    if (!ChainBones(s.chains + i * kChainSize, &bone, &parent)) continue;
    Chain& c = s.all[i];
    c.shown = Blend(c.shown, c.target, blend);
    *bone = Mul(c.shown, *parent);
  }
}

void __fastcall HkSwing(uint8_t* mgr, float dt, bool reset) {
  // Las llamadas en vueltas (acomodar el pelo al aparecer) no son un cuadro.
  if (_ReturnAddress() != g_swingFrom) {
    g_origSwing(mgr, dt, reset);
    return;
  }
  StepSwing(mgr, dt, reset, [=](float t) { g_origSwing(mgr, t, reset); });
}

// Lo mismo en las escenas donde el juego parte el cuadro en pasos chicos. Ahí
// redondea los cuadros cortos hacia arriba, a 1/30: con 60 FPS el pelo va al doble.
// El tiempo de verdad se lee del cuerpo, y cada paso es ese 1/30 que ya manda.
void __fastcall HkSubsteps(uint8_t* body, float dt, float step, bool reset) {
  uint8_t* mgr = Rd<uint8_t*>(body, g_bodySwing);
  if (!mgr || _ReturnAddress() != g_substepsFrom) {
    g_origSubsteps(body, dt, step, reset);
    return;
  }
  const float real = Rd<float>(body, kBodyTime) * Rd<float>(body, g_bodySpeed);
  StepSwing(mgr, real, reset, [=](float) { g_origSubsteps(body, dt, step, reset); });
}

// El viento de las cadenas: 60 muestras por segundo, sin perder el sobrante.
void __fastcall HkWind(uint8_t* mgr, const float* wind, float dt, bool keepSign) {
  if (!(dt > kPaused) || dt >= kWhole) {
    g_origWind(mgr, wind, dt, keepSign);
    return;
  }
  Swing& s = g_swings.Of(mgr);
  s.samples += dt * 60;
  const float n = std::floor(s.samples + 0.06f);
  s.samples -= n;
  g_origWind(mgr, wind, (n + 0.5f) / 60 - 0.001f, keepSign);
}

// ---- Tela ----

// Las tres clases de tela que usan los personajes: malla, tiras de huesos y capa.
struct Kind {
  size_t count, list;             // en el administrador
  size_t now, before, data;       // en la tela: lo simulado, la otra copia y sus datos
  size_t stride;                  // por punto
};
constexpr Kind kKinds[] = {
    {0x1C, 0x40, 0x1C8, 0x1D0, 0x198, 0x10},
    {0x20, 0x48, 0x1A0, 0x1A0, 0x198, 0xE0},
    {0x24, 0x50, 0x190, 0x1A0, 0x1C8, 0x10},
};
constexpr int kStrips = 1;
constexpr size_t kOtherKinds[] = {0x28, 0x2C, 0x30, 0x34, 0x38};
constexpr size_t kMgrModel = 0x68, kHidden = 0x14, kFlags = 0xB8, kMode = 0xC0;
constexpr size_t kRoot = 0x18, kRootSize = 0x80;    // la matriz del cuerpo y su inversa
constexpr uint32_t kResetFlags = 0x1 | 0x200;       // hay que acomodarla
constexpr uint32_t kSameFlags = 0x2 | kResetFlags;  // 0x2 = detenida
constexpr uint32_t kMaxPoints = 8192;
struct Piece {
  uint8_t* obj = nullptr;
  uint8_t *now = nullptr, *before = nullptr;
  int kind = 0;
  uint32_t points = 0, anchors = 0, flags = 0, mode = 0;
  bool hidden = false;

  bool operator==(const Piece&) const = default;
};

struct Fabric {
  Piece piece;
  std::vector<uint8_t> sim, left;  // lo simulado y lo que se dejó en la memoria del juego
  uint8_t root[kRootSize];
};

struct Cloth {
  ULONGLONG used = 0;
  Clock clock;
  std::vector<Fabric> all;
  std::vector<Piece> pieces;  // para comparar, sin pedir memoria en cada cuadro
  std::vector<float> scratch;
  Past body, holder;
};
Book<Cloth> g_cloths;

// false = trae algo que no usan los personajes: que siga como siempre.
bool List(const uint8_t* mgr, std::vector<Piece>* out) {
  out->clear();
  for (size_t off : kOtherKinds)
    if (Rd<uint32_t>(mgr, off)) return false;
  const uint32_t view = Rd<uint32_t>(Rd<const uint8_t*>(mgr, kMgrModel), 0);
  for (int k = 0; k < 3; ++k) {
    const Kind& kind = kKinds[k];
    const uint32_t count = Rd<uint32_t>(mgr, kind.count);
    uint8_t* const* list = Rd<uint8_t* const*>(mgr, kind.list);
    if (count > 256) return false;
    for (uint32_t i = 0; i < count; ++i) {
      Piece p;
      p.obj = list[i];
      if (!p.obj) continue;
      const uint8_t* data = Rd<const uint8_t*>(p.obj, kind.data);
      p.now = Rd<uint8_t*>(p.obj, kind.now);
      p.before = Rd<uint8_t*>(p.obj, kind.before);
      if (!data || !p.now || !p.before) return false;
      p.kind = k;
      p.points = Rd<uint32_t>(data, k == kStrips ? 8 : 4);
      p.anchors = k == kStrips ? 0 : Rd<uint32_t>(data, 8);
      if (p.points > kMaxPoints || p.anchors > p.points) return false;
      p.flags = Rd<uint32_t>(p.obj, kFlags) & kSameFlags;
      p.mode = Rd<uint32_t>(p.obj, kMode);
      p.hidden = (Rd<uint32_t>(p.obj, kHidden) >> (view & 31)) & 1;
      out->push_back(p);
    }
  }
  return true;
}

// El juego turna las dos copias en cada paso: no cuenta como cambio.
bool SamePiece(Piece a, const Piece& b) {
  if (a.now == b.before && a.before == b.now) std::swap(a.now, a.before);
  return a == b;
}

size_t Bytes(const Piece& p) { return p.points * kKinds[p.kind].stride; }

// ¿Siguen siendo las mismas telas, tal como se dejaron?
bool Untouched(const Cloth& c) {
  if (c.pieces.size() != c.all.size()) return false;
  for (size_t i = 0; i < c.all.size(); ++i) {
    const Fabric& f = c.all[i];
    if (!SamePiece(c.pieces[i], f.piece) || (c.pieces[i].flags & kResetFlags) ||
        std::memcmp(c.pieces[i].now, f.left.data(), f.left.size()) != 0)
      return false;
  }
  return true;
}

// Lo que se ve, un tramo más cerca de lo simulado. En `f.left` está lo del cuadro anterior.
void Approach(Fabric* f, float blend) {
  const Piece& p = f->piece;
  if (p.kind == kStrips) {
    for (uint32_t i = 0; i < p.points; ++i) {
      Mat a, b;
      std::memcpy(&a, f->left.data() + i * kKinds[kStrips].stride, sizeof a);
      std::memcpy(&b, f->sim.data() + i * kKinds[kStrips].stride, sizeof b);
      a = Blend(a, b, blend);
      std::memcpy(p.now + i * kKinds[kStrips].stride, &a, sizeof a);
    }
    return;
  }
  const float* from = reinterpret_cast<const float*>(f->left.data());
  const float* to = reinterpret_cast<const float*>(f->sim.data());
  float* out = reinterpret_cast<float*>(p.now);
  // Lo cosido al cuerpo lo pone Anchor.
  std::memcpy(out, to, p.anchors * kKinds[p.kind].stride);
  for (size_t i = p.anchors * size_t{4}; i < p.points * size_t{4}; ++i) out[i] = from[i] + (to[i] - from[i]) * blend;
}

// Donde el cuerpo tiene ahora lo cosido.
void Anchor(Cloth* c, const Piece& p) {
  if (p.kind == kStrips || !p.anchors) return;
  c->scratch.resize((p.points + size_t{4}) * 8);
  float* out = reinterpret_cast<float*>((reinterpret_cast<uintptr_t>(c->scratch.data()) + 15) & ~uintptr_t{15});
  float* spare = out + p.points * size_t{4} + 4;
  std::memcpy(out, p.now, p.anchors * size_t{16});
  (p.kind == 0 ? g_clothAnchors : g_capeAnchors)(p.obj, out, spare, nullptr);
  for (uint32_t i = 0; i < p.anchors; ++i) out[i * size_t{4} + 3] = 1;
  std::memcpy(p.now, out, p.anchors * size_t{16});
}

void Leave(Fabric* f) {
  if (f->piece.before != f->piece.now) std::memcpy(f->piece.before, f->piece.now, Bytes(f->piece));
  std::memcpy(f->left.data(), f->piece.now, f->left.size());
}

void __fastcall HkCloth(uint8_t* mgr, float dt) {
  Cloth& c = g_cloths.Of(mgr);
  if (!List(mgr, &c.pieces) || c.pieces.empty()) {
    c.all.clear();
    c.clock.Restart();
    g_origCloth(mgr, dt);
    return;
  }
  const uint8_t* model = Rd<const uint8_t*>(mgr, kMgrModel);
  const bool bodies = c.body.Begin(AllBones(model)) & c.holder.Begin(AllBones(Rd<const uint8_t*>(model, 0x18)));
  const bool same = Untouched(c);
  if (!same || !bodies) c.clock.Restart();
  float time = dt, at = 1, blend = 1;
  const Clock::Kind kind = c.clock.Next(dt, &time, &at, &blend);
  g_clothTally.Count(kind != Clock::kBetween, "tela");

  if (kind != Clock::kBetween) {
    if (same) {  // el juego sigue desde lo que simuló, no desde lo que se estaba viendo
      for (size_t i = 0; i < c.all.size(); ++i) {
        std::memcpy(c.pieces[i].now, c.all[i].sim.data(), c.all[i].sim.size());
        std::memcpy(c.pieces[i].obj + kRoot, c.all[i].root, kRootSize);
      }
    }
    c.body.Place(at);
    c.holder.Place(at);
    g_origCloth(mgr, time);
    c.body.Back();
    c.holder.Back();
    if (!List(mgr, &c.pieces)) c.pieces.clear();
    c.all.resize(c.pieces.size());
    for (size_t i = 0; i < c.all.size(); ++i) {
      Fabric& f = c.all[i];
      f.piece = c.pieces[i];
      f.sim.assign(f.piece.now, f.piece.now + Bytes(f.piece));
      std::memcpy(f.root, f.piece.obj + kRoot, kRootSize);
      if (kind == Clock::kPass || f.left.size() != f.sim.size()) f.left = f.sim;
    }
  }
  c.body.End();
  c.holder.End();
  if (kind == Clock::kPass) return;

  for (size_t i = 0; i < c.all.size(); ++i) {
    c.all[i].piece = c.pieces[i];
    if (!c.pieces[i].hidden) Approach(&c.all[i], blend);
  }
  g_origCloth(mgr, 0);  // con 0 el juego solo las lleva con el cuerpo
  for (Fabric& f : c.all) {
    if (!f.piece.hidden) Anchor(&c, f.piece);
    Leave(&f);
  }
}

// ---- Dónde ----

constexpr const char* kSwing =
    "48 89 5C 24 10 48 89 6C 24 18 57 48 83 EC 30 33 FF 0F 29 74 24 20 8B D7 C6 81 C8 25 00 00 00 41 0F B6 E8";
constexpr const char* kWind =
    "48 89 5C 24 08 F3 0F 58 15 ?? ?? ?? ?? 45 33 C0 4C 8B D2 41 8B D8 F3 0F 59 15 ?? ?? ?? ?? F3 4C 0F 2C DA";
constexpr const char* kSubsteps =
    "40 53 48 83 EC 40 48 83 B9 ?? ?? ?? ?? 00 48 8B D9 0F 29 74 24 30 0F 28 F1 0F 29 7C 24 20 0F 28 FA 74 4F "
    "0F 57 C0 0F 2F C1 77 47";
constexpr const char* kCloth =
    "48 89 5C 24 18 48 89 74 24 20 57 48 83 EC 40 48 8B 41 68 33 FF 48 8B D9 0F 29 74 24 30 0F 28 F1 48 89 6C 24 50 "
    "8B EF 8B 30 39 79 1C";
constexpr const char* kClothAnchors =
    "4C 89 44 24 18 48 89 54 24 10 55 57 41 56 41 57 48 8D AC 24 78 FF FF FF 48 81 EC 88 01 00 00 48 8B 81 98 01 00 00 "
    "4D 8B F9 48 8B F9 4C 63 58 20";
constexpr const char* kCapeAnchors =
    "4C 89 44 24 18 48 89 54 24 10 55 57 41 56 41 57 48 8D AC 24 78 FF FF FF 48 81 EC 88 01 00 00 48 8B 81 C8 01 00 00 "
    "4D 8B F9 48 8B F9 4C 63 58 10";

// Inicio de la función que contiene `p` (tabla de excepciones del exe).
uint8_t* FunctionStart(uint8_t* p) {
  DWORD64 base = 0;
  PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(p), &base, nullptr);
  for (int i = 0; rf && i < 8; ++i) {
    const uint8_t* ui = reinterpret_cast<const uint8_t*>(base + rf->UnwindData);
    if (!((ui[0] >> 3) & UNW_FLAG_CHAININFO)) return reinterpret_cast<uint8_t*>(base + rf->BeginAddress);
    const unsigned codes = ui[2];
    rf = reinterpret_cast<PRUNTIME_FUNCTION>(const_cast<uint8_t*>(ui) + 4 + ((codes + 1) & ~1u) * 2);
  }
  return nullptr;
}

using Calls = std::vector<uint8_t*>;

// Las llamadas a cada una de estas funciones, de una sola pasada.
template <size_t N>
void FindCalls(uint8_t* const (&targets)[N], Calls (&out)[N]) {
  for (uint8_t* p : aob::FindAll("E8")) {
    const uint8_t* to = aob::Rel32(p + 1);
    for (size_t i = 0; i < N; ++i)
      if (to == targets[i]) out[i].push_back(p);
  }
}

// La llamada a `target` que hace una función que también llama a una de `marks`:
// la de cada cuadro. Devuelve a dónde regresa.
uint8_t* FrameCall(const Calls& calls, const Calls& marks) {
  uint8_t* found = nullptr;
  for (uint8_t* call : calls) {
    uint8_t* fn = FunctionStart(call);
    if (!fn) continue;
    for (uint8_t* mark : marks) {
      if (FunctionStart(mark) != fn) continue;
      if (found && found != call + 5) return nullptr;  // no se adivina
      found = call + 5;
    }
  }
  return found;
}

unsigned long long Rva(const void* p) {
  return p ? static_cast<const uint8_t*>(p) - reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)) : 0;
}

bool Hook(uint8_t* at, void* detour, void** orig) {
  return MH_CreateHook(at, detour, orig) == MH_OK && MH_EnableHook(at) == MH_OK;
}

}  // namespace

bool Find() {
  g_swingAt = aob::FindUnique(kSwing);
  g_windAt = aob::FindUnique(kWind);
  g_substepsAt = aob::FindUnique(kSubsteps);
  g_clothAt = aob::FindUnique(kCloth);
  g_clothAnchors = reinterpret_cast<Anchors_t>(aob::FindUnique(kClothAnchors));
  g_capeAnchors = reinterpret_cast<Anchors_t>(aob::FindUnique(kCapeAnchors));
  if (!g_swingAt || !g_windAt || !g_substepsAt || !g_clothAt || !g_clothAnchors || !g_capeAnchors) return false;
  g_bodySwing = Rd<uint32_t>(g_substepsAt, 9);
  Calls calls[4];
  FindCalls({g_swingAt, g_substepsAt, g_clothAt, g_windAt}, calls);
  g_substepsFrom = FrameCall(calls[1], calls[2]);
  // En Firis la hace la misma función que mueve la tela; en Lydie, la que manda el viento.
  Calls marks = calls[2];
  marks.insert(marks.end(), calls[3].begin(), calls[3].end());
  g_swingFrom = FrameCall(calls[0], marks);
  if (!g_swingFrom || !g_substepsFrom) return false;
  // movss xmm6, [rsi+rapidez] ; xorps xmm9, xmm9 ; mulss xmm6, [rsi+0x10]
  for (const uint8_t* p = FunctionStart(g_substepsFrom); p && p < g_substepsFrom; ++p)
    if (std::memcmp(p, "\xF3\x0F\x10\xB6", 4) == 0 && std::memcmp(p + 8, "\x45\x0F\x57\xC9\xF3\x0F\x59\x76\x10", 9) == 0)
      g_bodySpeed = Rd<uint32_t>(p, 4);
  return g_bodySpeed != 0;
}

bool Install(Log_t log) {
  g_log = log;
  const bool ok = Hook(g_clothAt, reinterpret_cast<void*>(&HkCloth), reinterpret_cast<void**>(&g_origCloth)) &&
                  Hook(g_swingAt, reinterpret_cast<void*>(&HkSwing), reinterpret_cast<void**>(&g_origSwing)) &&
                  Hook(g_substepsAt, reinterpret_cast<void*>(&HkSubsteps), reinterpret_cast<void**>(&g_origSubsteps)) &&
                  Hook(g_windAt, reinterpret_cast<void*>(&HkWind), reinterpret_cast<void**>(&g_origWind));
  if (!ok) {
    LOG("Fixes: ropa y pelo: no se pudo enganchar todo; lo que falte cambia con los FPS, como siempre");
    return false;
  }
  LOG("Fixes: ropa y pelo: se mueven como a 30 FPS (tela exe+0x%llX, cadenas exe+0x%llX desde exe+0x%llX y exe+0x%llX, "
      "viento exe+0x%llX)",
      Rva(g_clothAt), Rva(g_swingAt), Rva(g_swingFrom), Rva(g_substepsFrom), Rva(g_windAt));
  return true;
}

}  // namespace physicsrate
