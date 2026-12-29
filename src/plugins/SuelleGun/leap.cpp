// Los enemigos enojados brincan lo corto que tienen enfrente, con un ataque suyo.
//
// Así persigue el juego (ai_tracking.nut y parecidos): el enemigo va derecho hacia la
// jugadora y cada cuadro revisa, a 60 cm del piso, si algo tapa lo que va a andar en
// el siguiente segundo (isHitCollision). Si sí, se para donde esté y espera; y si lo
// atora algo más bajo, ni cuenta se da. Aquí, al enojado que tiene enfrente algo que
// puede librar se le pausa el guion un rato y lo lleva el plugin:
//   - Corre hasta enfrente del obstáculo, con su animación y su velocidad de siempre.
//   - Agarra vuelo: el principio de un ataque suyo que de veras despega (kFamilies).
//   - Vuela. El juego ya sabe hacer volar a quien diga que está en el aire (cerebro,
//     lugar 24; los enemigos siempre dicen que no): se le da la velocidad hacia
//     arriba y la gravedad y los choques los pone él (0x2B0D80). El ataque va más
//     rápido o más lento para que caiga junto con el cuerpo.
//   - Cae, y el guion sigue donde iba. Si te cae encima empieza la batalla, como
//     siempre que te toca uno.
// Qué tan alto y qué tan lejos sale de medir el obstáculo con rayos (MakePlan). Lo
// que pasa de 2 metros, las orillas del mapa y lo que no tiene dónde caer no se
// brinca: ahí se quedan parados, como en el juego.
// Las direcciones son solo referencia; todo sale de patrones y de RTTI.
#include "leap.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <iterator>

#include "aob.h"
#include "barrel.h"

namespace sg::leap {
namespace {

Game g;
#define LOG(...) g.api->Log(__VA_ARGS__)
std::atomic<bool> g_broken{false}, g_forget{false};

// ---------------------------------------------------------------------------
// Del juego
// ---------------------------------------------------------------------------

constexpr size_t kVtThinkMode = 6, kVtMoveSpeed = 10, kVtAir = 24, kVtThink = 32;  // cerebro
constexpr size_t kVtUpdate = 5, kVtPhysics = 6;                                    // enemigo
constexpr size_t kEnemies = 0x58, kEnemiesEnd = 0x60;                              // administrador
// Personaje: su cuerpo, su velocidad en el aire (m/s) y sus marcas.
constexpr size_t kChrBody = 0x20, kChrVel = 0xB0, kChrRadius = 0xC8;
constexpr size_t kChrActive = 0xDC, kChrHittable = 0xE0, kChrBodyOn = 0xE3, kChrPlaced = 0xE4, kChrWeight = 0xE5,
                 kChrBodyOk = 0xE6, kChrNoFloor = 0xEA;
constexpr size_t kBodyControl = 8, kBodyFeet = 0x20;  // del centro a los pies, negativo
constexpr size_t kControlTouching = 0x48;             // quedó sobre algo
// Cerebro: quién lo mueve, el reloj de su guion, lo que se mueve en este cuadro, su
// lugar en el mapa y una pausa en segundos (mientras dura no corre el guion).
constexpr size_t kBrainMover = 8, kBrainTimer = 0x2C, kBrainMove = 0x54, kBrainPlace = 0x78, kBrainPause = 0x80;
constexpr size_t kMoverPos = 0x10;

using Think_t = bool (*)(uint8_t* brain, float dt);
using Air_t = bool (*)(uint8_t* brain);
using SetAction_t = void (*)(uint8_t* mover, uint8_t* action);
// setMotionNo y setMotionNoWithOffset de los guiones.
using Motion_t = void (*)(uint8_t* chr, int id, int variant, float blend, float speed, bool loop, bool force);
Think_t g_origThink = nullptr;
Air_t g_origAir = nullptr;
SetAction_t g_setAction = nullptr;  // quita el movimiento que traía y pone otro
Motion_t g_motion = nullptr, g_motionOffset = nullptr;
float g_gravity = 0;  // cm/s²

constexpr uint32_t kSolid = 0x10F;  // terreno, objetos y orillas: con lo que choca un cuerpo
constexpr uint32_t kGround = 1;     // el terreno
constexpr float kEyes = 60;         // cm del piso: a esa altura revisa el juego
constexpr float kShins = 25;        // y a esta se busca lo que lo atora

// ---------------------------------------------------------------------------
// Con qué ataque brinca cada familia
// ---------------------------------------------------------------------------

// Segundos de la animación: desde dónde se ve, cuándo despega, cuándo cae y hasta
// dónde se deja correr. Si cae con otra (`fall`), `down` es donde se acaba la primera.
struct Clip {
  int id;
  float from, up, down, end;
  int fall = 0;
  float fallDown = 0, fallEnd = 0;
};
struct Family {
  int first, last;  // números de personaje (chara_no.xml)
  Clip clip;
};
// Medidos en las animaciones del juego, con la malla completa. A los que faltan
// ninguno los despega: ollas (marioneta: se estira lo de adentro, la olla no se
// mueve), flor, caballero de hueso, hada y remplir mediano. Los que están quietos
// (dragones, jefes) no persiguen.
constexpr Family kFamilies[] = {
    {20, 23, {1050, 0.35f, 0.62f, 2.50f, 2.55f}},                       // remplir chico (cuerpo de puni)
    {45, 53, {1050, 0.35f, 0.62f, 2.50f, 2.55f}},                       // puni
    {149, 149, {1050, 0.35f, 0.62f, 2.50f, 2.55f}},                     // puni
    {54, 60, {1040, 2.45f, 2.70f, 3.28f, 3.70f}},                       // fantasma
    {66, 72, {1030, 0.85f, 1.15f, 1.50f, 1.52f, 1032, 0.50f, 0.95f}},   // homm: maroma y clava el pico
    {73, 79, {1040, 0.35f, 0.55f, 1.66f, 1.66f, 1042, 0.20f, 0.50f}},   // conejo
    {93, 99, {1050, 0.25f, 0.55f, 1.00f, 1.05f, 1022, 0.25f, 0.55f}},   // murciélago: aletea y cae con las garras
    {100, 105, {1022, 1.70f, 1.95f, 2.53f, 2.75f}},                     // hongo
    {106, 111, {1040, 0.25f, 0.48f, 1.07f, 1.25f}},                     // tortuga
    {113, 117, {1030, 0.75f, 1.03f, 1.16f, 1.16f, 1032, 1.00f, 1.30f}}, // medusa
    {118, 124, {1023, 0.60f, 0.86f, 1.36f, 1.75f}},                     // golem
    {125, 130, {1020, 0.25f, 0.45f, 0.97f, 1.30f}},                     // grifo
    {32, 35, {1030, 0.40f, 0.60f, 1.75f, 2.10f}},                       // gárgola
    {36, 39, {1031, 0.10f, 0.22f, 0.70f, 0.95f}},                       // remplir grande
    {144, 144, {1050, 0.50f, 0.80f, 1.50f, 1.65f}},                     // erythro
    {145, 145, {1030, 0.20f, 0.42f, 1.00f, 1.20f}},                     // monedas
    {146, 146, {1030, 0.00f, 0.08f, 0.48f, 0.75f}},                     // abeja reina
    {147, 147, {1040, 1.20f, 1.62f, 2.07f, 2.07f, 1042, 0.05f, 0.50f}}, // gigante
};
const Clip* ClipOf(const uint8_t* enemy) {
  const uint8_t* model = Rd<uint8_t*>(enemy, kChrModel);
  const int who = model ? Rd<int>(model, g.charaNumber) : -1;
  for (const Family& f : kFamilies)
    if (who >= f.first && who <= f.last) return &f.clip;
  return nullptr;
}

// ---------------------------------------------------------------------------
// Medir el obstáculo
// ---------------------------------------------------------------------------

constexpr float kHighest = 230;     // cm sobre el piso: lo más que sube
constexpr float kOver = 18;         // cm que pasa por encima
constexpr float kGap = 40;          // cm que deja enfrente al despegar
constexpr float kReach = 450;       // cm: lo más lejos que cae (más 1.2 veces lo ancho que sea)
constexpr float kFast = 1000;       // cm/s: más que esto se ve como si lo aventaran
constexpr float kCalm = 650;        // si ya va a menos, no hace falta subir más
constexpr float kWalkable = 0.7f;   // una cara así de acostada es subida, no obstáculo
constexpr float kNoFloor = -1e6f;
const char* const kFree = "";       // nada la tapa

struct Plan {
  V3 dir;         // hacia ella, por el piso
  float run = 0;  // cm que faltan para llegar a donde despega
  float landY = 0;
  float up = 0;   // cm/s al despegar
  float air = 0;  // s que dura
  // A cuántos cm del despegue va en cada momento: a los t1 s ya pasó por arriba del
  // obstáculo pero todavía no lo cruza; a los t2 ya lo cruzó y empieza a bajar de él.
  float t1 = 0, s1 = 0, t2 = 0, s2 = 0, goal = 0;
  float top = 0, rise = 0;  // alto del obstáculo y del brinco
};

float Along(const Plan& p, float t) {
  if (t >= p.air) return p.goal;
  if (t < p.t1) return p.s1 * t / p.t1;
  if (t < p.t2) return p.s1 + (p.s2 - p.s1) * (t - p.t1) / (p.t2 - p.t1);
  return p.s2 + (p.goal - p.s2) * (t - p.t2) / (p.air - p.t2);
}

float FloorBelow(V3 at, float len) {
  V3 hit, normal;
  // Desde ciertas alturas exactas el rayo del juego no ve el terreno: tantito más abajo sí.
  for (const float less : {0.0f, 3.0f})
    if (g.ray(at - V3{0, less, 0}, {0, -1, 0}, len - less, kSolid, &hit, &normal)) return hit.y;
  return kNoFloor;
}

// El brinco más bajo que libra `top` y cae a `goal` sin ir demasiado rápido. No pasa
// de `before` cm hasta estar más arriba que el obstáculo, y cuando vuelve a bajar a
// esa altura ya va en `after`.
bool SolveJump(Plan* p, float before, float after, float drop, float highest) {
  float best = kFast;
  for (float h = std::max({p->top + kOver, drop + 30, 60.0f}); h <= highest; h += 10) {
    const float v = std::sqrt(2 * g_gravity * h), air = (v + std::sqrt(v * v - 2 * g_gravity * drop)) / g_gravity;
    const float q = std::sqrt(v * v - 2 * g_gravity * (p->top + kOver / 2));
    const float t1 = (v - q) / g_gravity, t2 = std::min((v + q) / g_gravity, air - 0.03f);
    const float s1 = std::min(before, p->goal * t1 / air), s2 = std::max(after, p->goal * t2 / air);
    if (t2 <= t1) continue;
    const float peak = std::max({s1 / t1, (s2 - s1) / (t2 - t1), (p->goal - s2) / (air - t2)});
    if (peak >= best) continue;
    best = peak;
    p->up = v, p->air = air, p->rise = h;
    p->t1 = t1, p->s1 = s1, p->t2 = t2, p->s2 = s2;
    if (peak <= kCalm) break;
  }
  return best < kFast;
}

// Cómo brincar lo que hay entre `pos` y ella. Null si se puede; si no, por qué no.
// `here`: despega de donde está, sin acercarse más. `low`: ya está atorado con algo.
const char* MakePlan(const uint8_t* enemy, V3 pos, V3 her, bool here, bool low, Plan* out) {
  const float radius = Rd<float>(enemy, kChrRadius);
  const float tall = -2 * Rd<float>(Rd<uint8_t*>(enemy, kChrBody), kBodyFeet);
  float wide = std::min(radius * 0.8f, 120.0f);  // a cada lado: el cuerpo es redondo
  Plan p;
  const V3 line = her - pos;
  const float len = Len(line), dist = std::hypot(line.x, line.z);
  if (dist < 40) return kFree;
  p.dir = {line.x / dist, 0, line.z / dist};
  const V3 right{p.dir.z, 0, -p.dir.x};
  V3 lines[3] = {{}, right * wide, right * -wide};

  // Lo primero que tiene enfrente a esa altura: derecho hacia ella, o parejo con el
  // piso. A cuántos cm, o -1. Una subida del terreno la camina; a un objeto, por muy
  // tendido que esté, el juego ya no lo deja acercarse.
  V3 at, normal;
  bool hill = false;
  const auto front = [&](float up, V3 side) {
    const V3 eyes = pos + side + V3{0, up, 0};
    float d = -1;
    for (const bool level : {false, true}) {
      const V3 way = level ? p.dir : line * (1 / len);
      const float far_ = level ? dist : len;
      if (!g.ray(eyes, way, far_, kSolid, &at, &normal)) continue;
      if (normal.y > kWalkable && !g.ray(eyes, way, far_, kSolid & ~kGround, &at, &normal)) hill = true;
      else if (const float x = Dot(at - eyes, p.dir); d < 0 || x < d) d = x;
    }
    return d;
  };
  const float center = front(low ? kShins : kEyes, {});
  if (center < 0 && !low) return hill ? "es una subida" : kFree;
  // Lo que haya a los lados o más abajo cuenta si está casi a la par, o si es lo que lo atora.
  float edge = center;
  const auto widen = [&] {
    for (const float up : {kEyes, kShins})
      for (const V3& side : lines)
        if (const float d = front(up, side); d >= 0 && (edge < 0 || d < edge) && (low || d > center - radius - 100)) edge = d;
    return edge >= 0 && edge < radius + 60;
  };
  if (!widen() && low) {  // lo que lo atora apenas le roza un costado
    wide = radius + 2;
    lines[1] = right * wide, lines[2] = right * -wide;
    if (!widen()) return kFree;
  }

  // De dónde despega. De aquí en adelante todo se mide desde ahí.
  V3 from = pos;
  if (!here) p.run = std::max(edge - radius - kGap, 0.0f);
  if (p.run > 0) {
    from = from + line * (p.run / dist);
    from.y = std::max(from.y, pos.y) + kEyes;
    from.y = FloorBelow(from, 600);
    if (from.y == kNoFloor) return "no hay piso para despegar";
  }
  edge = std::max(edge - p.run, 0.0f);
  const float herSpot = dist - p.run;
  const float herFloor = FloorBelow(her + V3{0, 30, 0}, 400);
  const float herLevel = (herFloor == kNoFloor ? her.y : herFloor) - from.y;

  // Hasta dónde hay aire libre por encima, y hasta dónde sube sin pegar con el techo.
  const float reach = kReach + radius * 1.2f, past = std::max(wide + 8, radius * 0.7f + 10);
  const float room =
      g.ray(from + V3{0, kEyes, 0}, {0, 1, 0}, kHighest + tall, kSolid, &at, &normal) ? at.y - from.y : 1e6f;
  float high = std::min(kHighest, room - 10), clear = 0;
  for (;; high -= 40) {
    if (high < 100) return room < kHighest ? "hay techo" : "esta muy alto";
    clear = reach + wide;
    for (const V3& side : lines)
      if (g.ray(from + side + V3{0, high, 0}, p.dir, clear, kSolid, &at, &normal))
        clear = std::min(clear, Dot(at - from, p.dir));
    if (clear > edge + past + wide) break;
  }

  // El perfil de lo que hay abajo, cada 20 cm: lo más alto y lo más bajo de las tres líneas.
  constexpr float kSample = 20;
  constexpr int kSamples = 48;
  float hi[kSamples], lo[kSamples];
  int count = 0;
  for (float x = edge + 2; count < kSamples && x < clear - 1; x += kSample, ++count) {
    hi[count] = -1e9f, lo[count] = 1e9f;
    for (const V3& side : lines) {
      const float y = FloorBelow(from + side + p.dir * x + V3{0, high - 2, 0}, high + 250);
      hi[count] = std::max(hi[count], y == kNoFloor ? 1e9f : y - from.y);  // un hoyo tampoco sirve
      lo[count] = std::min(lo[count], y - from.y);
    }
  }
  // Lo primero del otro lado donde cabe parado: un piso más alto o más hondo solo si es
  // el de ella. Si el obstáculo es tan largo que no alcanza, se le sube y de ahí sigue.
  const float deep = std::min(-150.0f, herLevel - 40);
  const int around = static_cast<int>(std::ceil(wide / kSample));
  float limit = std::max(45.0f, herLevel + 40), behind = 0;  // hasta `behind` llega el obstáculo
  const auto fits = [&](int i) {
    if (i - around < 0 || i + around >= count) return false;
    for (int k = i - around; k <= i + around; ++k)
      if (hi[k] > limit || lo[k] < deep || hi[k] - lo[k] > 30 + wide || (k > i - around && std::fabs(hi[k] - hi[k - 1]) > 30))
        return false;
    return true;
  };
  const auto across = [&] {
    behind = edge + 10;
    for (int i = 0; i < count; ++i) {
      const float x = edge + 2 + i * kSample;
      if (hi[i] > limit) behind = x + kSample;
      else if (x >= behind + past && fits(i)) return i;
    }
    return -1;
  };
  int land = across();
  if (land < 0 && high - 60 > limit) {
    limit = high - 60;
    land = across();
  }
  if (land < 0) return "no hay donde caer";
  p.goal = edge + 2 + land * kSample;
  // Si ella está más allá y no hay nada en medio, le cae encima.
  if (herSpot > p.goal && herSpot < reach) {
    const int spot = static_cast<int>((herSpot - edge - 2) / kSample);
    bool open = spot < count;
    for (int i = land; open && i <= spot; ++i) open = hi[i] <= limit;
    if (open) p.goal = herSpot;
  }
  p.landY = FloorBelow(from + p.dir * p.goal + V3{0, high - 2, 0}, high + 250);
  if (p.landY == kNoFloor) return "no hay donde caer";
  const float drop = p.landY - from.y;

  // El alto del obstáculo: se baja hasta que algo tape.
  p.top = 50;
  for (float y = high - 5; y > p.top; y -= 10)
    for (const V3& side : lines)
      if (g.ray(from + side + V3{0, y, 0}, p.dir, behind, kSolid, &at, &normal)) p.top = y + 5;
  for (int i = 0; i < count && edge + 2 + i * kSample < behind; ++i)
    if (hi[i] < 1e6f) p.top = std::max(p.top, hi[i]);

  const float after = std::min(behind + radius * 0.7f, p.goal - 5);
  if (!SolveJump(&p, std::max(edge - radius - 2, 0.0f), after, drop, std::min(high, room - tall)))
    return room - tall < high ? "hay techo" : "no lo alcanza a librar";

  // Que el camino esté libre: el cuerpo en el aire y su cabeza.
  constexpr int kParts = 10;
  for (const V3& side : lines) {
    const float round = Len(side) * 0.35f;  // por abajo es redondo
    V3 last;
    for (int i = 0; i <= kParts; ++i) {
      const float t = p.t1 + (p.air * 0.96f - p.t1) * i / kParts;
      const V3 now = from + side + p.dir * Along(p, t) + V3{0, p.up * t - g_gravity * t * t / 2 + 6 + round, 0};
      const V3 step = now - last;
      if (i && g.ray(last, step * (1 / Len(step)), Len(step), kSolid, &at, &normal)) return "algo estorba en el camino";
      last = now;
    }
  }
  if (g.ray(from + V3{0, p.rise + tall - 10, 0}, p.dir, p.goal, kSolid, &at, &normal)) return "hay techo";
  *out = p;
  return nullptr;
}

// ---------------------------------------------------------------------------
// Los que van brincando. Todo corre donde el juego hace pensar a los enemigos.
// ---------------------------------------------------------------------------

enum class Step { Watch, Run, Windup, Air, Land };
struct Leap {
  const uint8_t *brain = nullptr, *place = nullptr;  // el lugar también: otro mapa puede reusar la memoria
  uint8_t* enemy = nullptr;
  const Clip* clip = nullptr;
  double seen = 0;  // ms
  V3 at;            // dónde iba el cuadro pasado
  Step step = Step::Watch;
  float t = 0;     // s en este paso
  float wait = 0;  // s para volver a intentar o a medir
  Plan plan;
  V3 start;          // de donde despegó
  V3 last;           // dónde iba cuando se revisó que avanzara
  float still = 0;   // s sin avanzar, o tocando algo en el aire
  bool low = false;  // lo atoró algo bajito
  bool falling = false;  // ya trae la animación de caer
  const char* why = nullptr;
};
Leap g_leaps[8];
int g_said = 0;  // para no llenar el registro

constexpr float kLook = 0.2f;      // s entre una medida y otra
constexpr float kRest = 0.8f;      // s después de caer antes de brincar otra vez
constexpr float kMinWindup = 0.15f;

uint8_t* EnemyOf(const uint8_t* brain) {
  uint8_t* mgr = *g.npcMgr;
  if (!mgr) return nullptr;
  auto** b = Rd<uint8_t**>(mgr, kEnemies);
  auto** e = Rd<uint8_t**>(mgr, kEnemiesEnd);
  for (; b && b < e; ++b)
    if (*b && Rd<const uint8_t*>(*b, kChrBrain) == brain) return *b;
  return nullptr;
}

Leap* Of(const uint8_t* brain) {
  for (Leap& l : g_leaps) {
    if (l.brain != brain) continue;
    if (Rd<const uint8_t*>(brain, kBrainPlace) == l.place && EnemyOf(brain) == l.enemy) return &l;
    l = {};
  }
  return nullptr;
}

Leap* Take(const uint8_t* brain) {
  uint8_t* enemy = EnemyOf(brain);
  const Clip* clip = enemy ? ClipOf(enemy) : nullptr;
  if (!clip) {
    static int told[16], count = 0;  // una vez por personaje
    const uint8_t* model = enemy ? Rd<uint8_t*>(enemy, kChrModel) : nullptr;
    const int who = model ? Rd<int>(model, g.charaNumber) : -1;
    if (count < 16 && std::find(told, told + count, who) == told + count) {
      told[count++] = who;
      LOG("SuelleGun: el personaje %d no brinca: no tiene un ataque para eso", who);
    }
    return nullptr;
  }
  Leap* use = nullptr;  // de los que solo miran, o de los que ya no existen
  const double old = g.api->NowMs() - 3000;
  for (Leap& l : g_leaps)
    if ((l.step == Step::Watch || l.seen < old) && (!use || l.seen < use->seen)) use = &l;
  if (!use) return nullptr;
  *use = {};
  use->brain = brain;
  use->place = Rd<const uint8_t*>(brain, kBrainPlace);
  use->enemy = enemy;
  use->clip = clip;
  return use;
}

// Con cuerpo, con peso, en el piso y pensando normal.
bool Ready(const uint8_t* enemy, uint8_t* brain) {
  return enemy[kChrActive] && enemy[kChrHittable] && enemy[kChrBodyOn] && enemy[kChrWeight] && enemy[kChrBodyOk] &&
         !enemy[kChrPlaced] && !enemy[kChrNoFloor] && Rd<uint8_t*>(enemy, kChrBody) &&
         Rd<uint8_t*>(enemy, kChrModel) && Rd<float>(brain, kBrainPause) <= 0 &&
         reinterpret_cast<int (*)(uint8_t*)>(g.brain[kVtThinkMode])(brain) == 0;
}

V3 Where(uint8_t* brain) { return Vec(reinterpret_cast<const float*>(Rd<uint8_t*>(brain, kBrainMover) + kMoverPos)); }

bool Her(V3* at) {
  uint8_t* chr = *g.player;
  uint8_t* model = chr ? Rd<uint8_t*>(chr, kChrModel) : nullptr;
  if (model) *at = Vec(ModelVec(model, 0x50));
  return model != nullptr;
}

// Lo que se mueve en este cuadro. El juego compara su posición con la del modelo para
// saber si se movió, y si no, no lo lleva a donde quedó el cuerpo: por eso el pelo.
void Move(uint8_t* brain, V3 by) {
  const float move[4] = {by.x, 0, by.z, 0};
  std::memcpy(brain + kBrainMove, move, sizeof move);
  auto* at = reinterpret_cast<float*>(Rd<uint8_t*>(brain, kBrainMover) + kMoverPos);
  Put(at, Vec(at) + V3{by.x, 0.01f, by.z});
}

void Turn(uint8_t* enemy, V3 dir, float dt) {
  const float yaw = ModelVec(Rd<uint8_t*>(enemy, kChrModel), 0x60)[1];
  const float turn = std::clamp(WrapAngle(std::atan2(dir.x, dir.z) - yaw), -10 * dt, 10 * dt);
  if (std::fabs(turn) > 1e-4f)
    reinterpret_cast<SetYaw_t>(Rd<void**>(enemy, 0)[kVtSetYaw])(enemy, WrapAngle(yaw + turn));
}

// La de correr, como la pide el guion de cada quien.
void RunMotion(uint8_t* enemy) {
  const char* script = g.script(enemy);
  if (std::strstr(script, "puni")) g_motionOffset(enemy, 1020, 1, 0.2f, 0.3f, true, false);
  else if (std::strstr(script, "ghost")) g_motionOffset(enemy, 20, 1, 0.2f, 1, true, false);
  else g_motion(enemy, std::strstr(script, "silent") ? 11 : 21, -1, 0.2f, 1, true, false);
}

// Un ataque, desde el segundo `from` y solo con los efectos que salen de ahí a `to`.
bool PlayAttack(uint8_t* enemy, int id, float blend, float speed, float from, float to) {
  uint8_t* model = Rd<uint8_t*>(enemy, kChrModel);
  MutedEffects mute(g.action(model, id), from * 60, to * 60);
  g_motion(enemy, id, -1, blend, speed, false, true);
  if (!MotionData(model + kMc, id)) return false;
  if (from > 0) Wr<float>(model, kMc + kMcTime, from);
  return true;
}

// A ese segundo, si todavía no llega: hacia atrás el juego soltaría otra vez los efectos.
void SkipTo(uint8_t* model, float time, float speed) {
  if (Rd<float>(model, kMc + kMcTime) < time) Wr<float>(model, kMc + kMcTime, time);
  Wr<float>(model, kMc + kMcSpeed, speed);
}

void Go(Leap& l, Step step) {
  l.step = step;
  l.t = 0;
  l.still = 0;
}

// Le regresa el control al guion, que vuelve a tomar rumbo en el siguiente cuadro.
void Release(Leap& l, uint8_t* brain, float rest) {
  Wr<float>(brain, kBrainTimer, 0);
  Go(l, Step::Watch);
  l.wait = rest;
}

void Say(Leap& l, const char* why) {
  if (l.why == why || !*why) return;
  l.why = why;
  if (g_said++ < 60) LOG("SuelleGun: el personaje %d no brinca: %s", Rd<int>(Rd<uint8_t*>(l.enemy, kChrModel), g.charaNumber), why);
}

// Antes de que piense. True si en este cuadro lo lleva el plugin: el guion no corre.
bool Before(uint8_t* brain, float dt) {
  if (g_forget.exchange(false))
    for (Leap& l : g_leaps) l = {};
  Leap* l = Of(brain);
  if (l && l->step != Step::Watch && Len(Where(brain) - l->at) > 300) {  // el juego lo cambió de lugar
    *l = {};
    l = nullptr;
  }
  if (!l || l->step == Step::Watch) {
    if (!g.on->load(std::memory_order_relaxed) || !g.angry(brain)) {
      if (l) *l = {};
      return false;
    }
    if (!l && !(l = Take(brain))) return false;
    l->seen = g.api->NowMs();
    // ¿Empuja y no avanza? Lo que pidió moverse el cuadro pasado contra lo que se movió.
    const V3 pos = Where(brain), moved = pos - l->last;
    const float want = std::hypot(Rd<float>(brain, kBrainMove), Rd<float>(brain, kBrainMove + 8));
    l->still = want > 30 * dt && std::hypot(moved.x, moved.z) < want * 0.3f ? l->still + dt : 0;
    l->last = pos;
    V3 her;
    if ((l->wait -= dt) > 0 || !Ready(l->enemy, brain) || !Her(&her)) return false;
    l->low = l->still > 0.4f;
    if (const char* no = MakePlan(l->enemy, pos, her, false, l->low, &l->plan)) {
      l->wait = no == kFree ? 0 : kLook;
      Say(*l, no);
      return false;
    }
    g_setAction(Rd<uint8_t*>(brain, kBrainMover), nullptr);
    RunMotion(l->enemy);
    g.angryIcon(l->enemy);
    Go(*l, Step::Run);
    l->wait = kLook;
    l->last = l->at = pos;
  } else if (l->step == Step::Run && !Ready(l->enemy, brain)) {
    Release(*l, brain, kLook);
    return false;
  }
  return true;
}

void Run(Leap& l, uint8_t* brain, float dt) {
  V3 her;
  const V3 pos = Where(brain);
  if ((l.wait -= dt) <= 0) {
    l.wait = kLook;
    const char* no = Her(&her) ? MakePlan(l.enemy, pos, her, false, l.low, &l.plan) : kFree;
    if (no) {  // ya no la tapa nada, o ya no se puede
      Say(l, no);
      return Release(l, brain, no == kFree ? 0 : kLook);
    }
    // Atorado con algo más bajito que lo que iba a brincar: ahora con eso.
    const V3 moved = pos - l.last;
    l.still = std::hypot(moved.x, moved.z) < 8 ? l.still + kLook : 0;
    l.last = pos;
    if (l.still > 1) return Release(l, brain, 2.5f);
    if (l.still > kLook * 1.5f && !l.low) l.low = true, l.wait = 0;
  }
  Turn(l.enemy, l.plan.dir, dt);
  const float speed = reinterpret_cast<float (*)(uint8_t*)>(g.brain[kVtMoveSpeed])(brain);
  const float step = std::min(speed * dt, l.plan.run);
  l.plan.run -= step;
  Move(brain, l.plan.dir * step);
  if (l.plan.run > 1) return;
  if (!PlayAttack(l.enemy, l.clip->id, 0.15f, 1, l.clip->from, l.clip->down)) {
    Say(l, "su modelo no trae ese ataque");
    RunMotion(l.enemy);
    return Release(l, brain, 10);
  }
  Go(l, Step::Windup);
}

void Windup(Leap& l, uint8_t* brain, float dt) {
  Move(brain, {});
  Turn(l.enemy, l.plan.dir, dt);
  uint8_t* model = Rd<uint8_t*>(l.enemy, kChrModel);
  const Clip& c = *l.clip;
  if (l.t + dt < std::max(c.up - c.from, kMinWindup)) {
    if (Rd<float>(model, kMc + kMcTime) >= c.up) Wr<float>(model, kMc + kMcSpeed, 0);
    return;
  }
  // Hacia donde esté ella ahora; si ya se quitó de ahí, brinca como iba.
  V3 her;
  const V3 pos = Where(brain);
  Plan now;
  if (Her(&her) && !MakePlan(l.enemy, pos, her, true, l.low, &now)) l.plan = now;
  l.start = pos;
  l.falling = false;
  const float up[4] = {0, l.plan.up / 100, 0, 0};
  std::memcpy(l.enemy + kChrVel, up, sizeof up);
  SkipTo(model, c.up, (c.down - c.up + c.fallDown) / l.plan.air);
  Go(l, Step::Air);
  Move(brain, l.plan.dir * std::min(Along(l.plan, dt), kFast * dt));
  if (g_said++ < 60)
    LOG("SuelleGun: el personaje %d brinca: obstaculo de %.0f cm, sube %.0f, cae a %.0f (%.2f s)",
        Rd<int>(model, g.charaNumber), l.plan.top, l.plan.rise, l.plan.goal, l.plan.air);
}

void Air(Leap& l, uint8_t* brain, float dt) {
  uint8_t* model = Rd<uint8_t*>(l.enemy, kChrModel);
  const Clip& c = *l.clip;
  const V3 pos = Where(brain);
  const bool touching = Rd<uint8_t*>(Rd<uint8_t*>(l.enemy, kChrBody), kBodyControl)[kControlTouching] != 0;
  if (touching && Rd<float>(l.enemy, kChrVel + 4) <= 0) {
    // Una orilla del obstáculo no es el piso: que resbale y siga cayendo.
    l.still += dt;
    if (pos.y > l.plan.landY + 35 && l.still < 0.25f) Wr<float>(l.enemy, kChrVel + 4, -2);
    else l.t = 1e3f;
  }
  if (l.t > l.plan.air + 1.5f) {
    std::memset(l.enemy + kChrVel, 0, 4 * sizeof(float));
    Move(brain, {});
    if (c.fall && !l.falling) PlayAttack(l.enemy, c.fall, 0.08f, 1, c.fallDown, c.fallEnd);
    SkipTo(model, c.fall ? c.fallDown : c.down, 1);
    return Go(l, Step::Land);
  }
  const float ahead = Along(l.plan, l.t + dt) - Dot(pos - l.start, l.plan.dir);
  Move(brain, l.plan.dir * std::clamp(ahead, 0.0f, kFast * dt));
  const float speed = (c.down - c.up + c.fallDown) / l.plan.air, time = Rd<float>(model, kMc + kMcTime);
  if (c.fall && !l.falling && time + speed * dt >= c.down) {
    l.falling = true;
    PlayAttack(l.enemy, c.fall, 0.1f, speed, 0, c.fallEnd);
  } else if (time >= (l.falling ? c.fallDown : c.down)) {
    Wr<float>(model, kMc + kMcSpeed, 0);  // falta para el piso: se queda así
  }
}

void Land(Leap& l, uint8_t* brain) {
  Move(brain, {});
  const Clip& c = *l.clip;
  if (l.t < (c.fall ? c.fallEnd - c.fallDown : c.end - c.down)) return;
  g.angryIcon(l.enemy);
  Release(l, brain, kRest);
}

// Después de que pensó: el juego ya movió sus relojes y su giro, y lo dejó quieto.
void After(uint8_t* brain, float dt) {
  Leap* l = Of(brain);
  if (!l) return;
  l->seen = g.api->NowMs();
  l->at = Where(brain);
  switch (l->step) {
    case Step::Watch: break;
    case Step::Run: Run(*l, brain, dt); break;
    case Step::Windup: Windup(*l, brain, dt); break;
    case Step::Air: Air(*l, brain, dt); break;
    case Step::Land: Land(*l, brain); break;
  }
  l->t += dt;
}

void Broke() {
  g_broken = true;
  for (Leap& l : g_leaps) l = {};
  LOG("SuelleGun: excepcion en el brinco de un enemigo; ya no brincan hasta reiniciar el juego");
}
bool SafeBefore(uint8_t* brain, float dt) {
  __try {
    return Before(brain, dt);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    Broke();
    return false;
  }
}
void SafeAfter(uint8_t* brain, float dt) {
  __try {
    After(brain, dt);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    Broke();
  }
}

bool HkThink(uint8_t* brain, float dt) {
  if (g_broken.load(std::memory_order_relaxed) || !(dt > 0) || !SafeBefore(brain, dt)) return g_origThink(brain, dt);
  const float pause = Rd<float>(brain, kBrainPause);
  Wr<float>(brain, kBrainPause, 1e6f);
  const bool r = g_origThink(brain, dt);
  Wr<float>(brain, kBrainPause, pause);
  SafeAfter(brain, dt);
  return r;
}

bool HkAir(uint8_t* brain) {
  for (const Leap& l : g_leaps)
    if (l.brain == brain) return l.step == Step::Air;
  return g_origAir(brain);
}

// Null si está todo; si no, qué falta.
const char* Find() {
  auto* think = static_cast<uint8_t*>(g.brain[kVtThink]);
  auto* physics = static_cast<uint8_t*>(g.enemy[kVtPhysics]);
  // Cómo piensa: xor edx, edx; movups [rbx+54h], xmm0; call PonerMovimiento(quien lo mueve, null).
  const uint8_t* action = aob::FindIn(think, 0x200, "33 D2 0F 11 43 54 E8 ?? ?? ?? ?? EB");
  const uint8_t* timer = aob::FindIn(think, 0x40, "0F C6 F6 00 E8 ?? ?? ?? ?? 48 8B 4B 08 0F 57 C0 0F 11 43 54 48 8B 41 08");
  if (!action || !timer || !aob::FindIn(aob::Rel32(timer + 5), 0x10, "F3 0F 10 41 2C") ||
      !aob::FindIn(think, 0x200, "F3 0F 10 83 80 00 00 00 0F 57 C9 0F 2F C1 76") ||
      !aob::FindIn(think, 0x200, "8B 8B 84 00 00 00 85 C9 74") ||
      !aob::FindIn(static_cast<uint8_t*>(g.enemy[kVtUpdate]), 0x200, "FF 90 00 01 00 00"))
    return "como piensan";
  if (std::memcmp(g.brain[kVtAir], "\x32\xC0\xC3", 3) != 0) return "si estan en el aire";
  // Su física: ¿está en el aire?, y si no le falta piso, la gravedad.
  const uint8_t* fall = aob::FindIn(physics, 0x400, "0F 10 05 ?? ?? ?? ?? 0F C6 CA FF 0F 59 F0");
  if (!fall || !aob::FindIn(physics, 0x400, "FF 90 C0 00 00 00 84 C0 0F 84 ?? ?? ?? ?? 80 BF EA 00 00 00 00") ||
      !aob::FindIn(physics, 0x400, "F3 0F 10 8F B4 00 00 00") || !aob::FindIn(physics, 0x400, "80 BF E5 00 00 00 00") ||
      !aob::FindIn(physics, 0x400, "48 8B 45 60 40 38 70 48 74"))
    return "como caen";
  g_gravity = Rd<float>(aob::Rel32(fall + 3), 4) * 100;
  if (!(g_gravity > 500 && g_gravity < 4000)) return "la gravedad";
  // Girar: movups [modelo+60h], xmm0; mov byte [modelo+F0h], 1.
  if (!aob::FindIn(static_cast<uint8_t*>(g.enemy[kVtSetYaw]), 0x80, "0F 11 44 11 60 C6 84 11 F0 00 00 00 01"))
    return "como giran";
  g_motion = reinterpret_cast<Motion_t>(aob::FindUnique(
      "40 53 48 83 EC 30 0F B6 44 24 70 48 8B D9 88 44 24 28 0F B6 44 24 68 88 44 24 20 E8 ?? ?? ?? ?? 48 8B 4B 10 F3 0F 10 "
      "4C 24 60 F3 0F 10 41 30"));
  g_motionOffset = reinterpret_cast<Motion_t>(aob::FindUnique(
      "48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 40 8B 81 84 00 00 00 45 8B F0 0F 29 74 24 30 0F 28 F3 8B F2 48 8B F9 "
      "3B C2 75"));
  if (!g_motion || !g_motionOffset) return "sus animaciones";
  g_setAction = reinterpret_cast<SetAction_t>(aob::Rel32(action + 7));
  return nullptr;
}

}  // namespace

bool Init(const Game& game) {
  g = game;
  if (!g.brain || !g.enemy || !g.npcMgr || !g.player || !g.charaNumber || !g.setSlot) return false;
  if (const char* missing = Find()) {
    LOG("SuelleGun: brinco de enemigos: no encontre %s", missing);
    return false;
  }
  g_origThink = reinterpret_cast<Think_t>(g.brain[kVtThink]);
  g_origAir = reinterpret_cast<Air_t>(g.brain[kVtAir]);
  if (!g.setSlot(g.brain + kVtAir, reinterpret_cast<void*>(&HkAir)) ||
      !g.setSlot(g.brain + kVtThink, reinterpret_cast<void*>(&HkThink)))
    return false;
  const auto rva = [](const void* p) {
    return static_cast<unsigned long long>(static_cast<const uint8_t*>(p) -
                                           reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)));
  };
  LOG("SuelleGun: brinco de enemigos: piensan exe+0x%llX, animacion exe+0x%llX y exe+0x%llX, gravedad %.0f",
      rva(reinterpret_cast<void*>(g_origThink)), rva(reinterpret_cast<void*>(g_motion)),
      rva(reinterpret_cast<void*>(g_motionOffset)), g_gravity);
  return true;
}

void Forget() { g_forget = true; }  // los olvida el hilo que los hace pensar

}  // namespace sg::leap
