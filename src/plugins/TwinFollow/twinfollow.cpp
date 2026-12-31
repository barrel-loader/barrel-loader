// TwinFollow — en Atelier Lydie & Suelle, la gemela que no controlas camina
// detrás de ti por el campo, como el Puni Drone de Firis pero a pie.
//
// De dónde sale (ver README, sección TwinFollow):
//   - Firis tiene FMFollow + FMBrainFollow: un personaje que cuelga del
//     jugador (player+0x1E8) y cuyo cerebro lo lleva a un punto fijo detrás de
//     él (50 de lado, 50 atrás, girado con el jugador), a 300 u/s y con una
//     "correa" de 300. No cambia de animación: solo se desliza.
//   - Lydie ya no tiene esas clases, pero su administrador de NPCs del campo
//     sabe meter a cualquier personaje como NPC: es lo que hace el comando de
//     evento ECT_FIELDMAP_CHARA_ADDITION (AddNpc). Las gemelas son los
//     personajes 0 y 1, y AddNpc se niega a crear a la que controlas.
//
// Qué hace el plugin, todo en el hilo del juego, dentro de NpcMgr::Update
// (el que recorre la lista de NPCs y llama su Update):
//   - Antes del original (la lista todavía no se recorre, así que se puede
//     tocar): crea a la gemela con AddNpc cuando el campo está en su estado
//     normal, le apaga la colisión y la pone cerca de ti; la quita si entra
//     un evento (FMStateEvent), si apagas la opción, si cambias de gemela o si
//     el mapa ya trae a su propia gemela (el taller, por ejemplo).
//   - Después del original (los NPCs ya se movieron): la mueve por el rastro
//     de tus pasos, como en los RPG clásicos. Así la altura sale del suelo por
//     donde pasaste y no atraviesa paredes. Elige la animación por su
//     velocidad, igual que el jugador: 0 = parada, 11 = caminar, 21 = correr.
//     Si se queda muy lejos (teletransporte, viaje rápido) aparece junto a ti.
//   - En los mapas bajo el agua le pone la misma burbuja que al jugador (el
//     efecto 3 del modelo, como FMPlayer cuando el tipo de campo es 0x22).
//
//   - Si golpeas un objeto con barra de vida, ella se para a tu lado y también le
//     pega, cada una con su ataque (Lydie con el bastón, Suelle a patadas).
//
// El NPC no tiene datos de NPC (no se puede platicar con ella) ni ruta: su
// cerebro no la mueve por su cuenta. Al cambiar de mapa el juego borra todos
// los NPCs y el plugin la vuelve a crear.
#include <windows.h>

#include <MinHook.h>
#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "aob.h"
#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;
#define LOG(...) g_api->Log(__VA_ARGS__)

std::atomic<bool> g_enabled{true};
std::atomic<int> g_distance{150};  // unidades del juego (cm)
int g_enabledId = -1;

// ---------------------------------------------------------------------------
// Funciones y offsets del juego (Lydie & Suelle)
// ---------------------------------------------------------------------------

using NpcUpdate_t = uint8_t (*)(uint8_t* mgr, uint8_t* ctx);
using AddNpc_t = uint8_t* (*)(uint8_t* mgr, int charaId, int state, int extra);
using GetInt_t = int (*)();
using SetPos_t = void (*)(uint8_t* chr, const float* pos);
using SetMotion_t = void (*)(uint8_t* chr, int motion, int sub, float blend, bool loop, bool restart);
using SetColl_t = void (*)(uint8_t* chr, bool on);
using SetYaw_t = void (*)(uint8_t* chr, float yaw);
using Dtor_t = void* (*)(uint8_t* obj, int flags);
using MapNpcs_t = void (*)(uint8_t* mgr, int fieldType, int mode);
using GetPtr_t = uint8_t* (*)();
// Burbuja del jugador bajo el agua: {modelo, efecto, índice}, como FMPlayer+0x1C8.
struct Bubble {
  uint8_t* model = nullptr;
  void* handle = nullptr;
  int idx = -1;
};
using BubbleAttach_t = void (*)(Bubble* b, uint8_t* model, int idx, bool sound);
using EffDetach_t = void (*)(uint8_t* model, int idx, void* effMgr);

NpcUpdate_t g_origUpdate = nullptr;
AddNpc_t g_addNpc = nullptr;
GetInt_t g_npcState = nullptr;  // lo que el comando de evento le pasa a AddNpc
SetPos_t g_setPos = nullptr;
SetMotion_t g_setMotion = nullptr;
SetColl_t g_setColl = nullptr;
uint8_t* const* g_stateMgr = nullptr;  // global del administrador de estados del campo
BubbleAttach_t g_bubbleAttach = nullptr;
EffDetach_t g_effDetach = nullptr;
GetPtr_t g_effOwner = nullptr;  // [resultado+8] = administrador de efectos
Dtor_t g_origNpcDtor = nullptr;
MapNpcs_t g_origMapNpcs = nullptr;
uint32_t g_posOff = 0xA0;              // posición del personaje sin modelo (se lee de SetPosition)

// NpcMgr: +0x10 jugador, +0x18/+0x20 vector de NPCs (begin/end).
constexpr size_t kMgrPlayer = 0x10, kMgrBegin = 0x18, kMgrEnd = 0x20;
// Personaje: +0x10 modelo, +0x18 cerebro, +0x84 animación actual, +0x98 id de personaje.
constexpr size_t kChrModel = 0x10, kChrBrain = 0x18, kChrMotion = 0x84, kChrId = 0x98;
// Esconderse cerca de la cámara: 0 = recién creado, 1 = a la vista, 2 = muy
// cerca, 3 = muy lejos; y si el juego lo dibuja y lo actualiza.
constexpr size_t kChrHideState = 0x08, kChrShown = 0xDC;
constexpr size_t kModelAnimSpeed = 0x30;   // float, velocidad de la animación
constexpr size_t kVtSetYaw = 15;           // slot de la vtable del personaje
constexpr size_t kBrainRunSpeed = 0x1D4;   // FMBrainUser: correr = velocidad >= esto * 0.6
constexpr size_t kBrainInAir = 0x1E8;      // FMBrainUser: byte, 1 mientras salta o cae
constexpr int kMotionIdle = 0, kMotionWalk = 11, kMotionRun = 21;
// Salto del jugador (FMBrainUser): despegue, cayendo, aterrizaje.
constexpr int kMotionJump = 70, kMotionFall = 71, kMotionLand = 72;
// La que pone FMBrainUser tras un rato parado ([brain+0x1C8] = 60 en todas las
// protagonistas) y quita al terminar: modelo +0x98 = animación, +0x41 = ya terminó.
constexpr int kMotionFidget = 60;
constexpr size_t kModelAnim = 0x98, kModelEnded = 0x41;
// Frío ("Cold Idle" de Improvements): empieza a temblar, y temblando en bucle.
constexpr int kMotionCold = 2130, kMotionColdLoop = 2131;
constexpr size_t kModelTime = 0x24, kModelEnd = 0x2C;  // segundos de la animación
constexpr float kColdSpeed = 1.25f;                    // 2130, igual que en Improvements
constexpr int kFieldUnderwater = 0x22;      // tipo de campo de los mapas bajo el agua
constexpr int kBubbleEffect = 3;            // efecto del modelo que usa FMPlayer para la burbuja
constexpr size_t kModelEffBegin = 0x6E8, kModelEffEnd = 0x6F0;  // vector de efectos del modelo

template <class T>
T Rd(const uint8_t* p, size_t off) {
  T v;
  std::memcpy(&v, p + off, sizeof v);
  return v;
}

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

// Vector del modelo (+0x50 posición, +0x60 rotación; y = yaw). El modelo tiene
// una base virtual: el offset real sale de [[modelo+8]+4].
float* ModelVec(uint8_t* model, size_t off) {
  const int vb = Rd<int>(Rd<uint8_t*>(model, 8), 4);
  return reinterpret_cast<float*>(model + vb + off);
}

struct V3 {
  float x = 0, y = 0, z = 0;
};
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float DistXZ(V3 a, V3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

V3 GetPos(uint8_t* chr) {
  uint8_t* model = Rd<uint8_t*>(chr, kChrModel);
  const float* p = model ? ModelVec(model, 0x50) : reinterpret_cast<const float*>(chr + g_posOff);
  return {p[0], p[1], p[2]};
}

float GetYaw(uint8_t* chr) {
  uint8_t* model = Rd<uint8_t*>(chr, kChrModel);
  return model ? ModelVec(model, 0x60)[1] : 0.0f;
}

void SetYaw(uint8_t* chr, float yaw) {
  auto vt = Rd<void**>(chr, 0);
  reinterpret_cast<SetYaw_t>(vt[kVtSetYaw])(chr, yaw);
}

constexpr float kPi = 3.14159265f;
float WrapAngle(float a) {
  while (a > kPi) a -= 2 * kPi;
  while (a < -kPi) a += 2 * kPi;
  return a;
}
// Adelante = (sin yaw, 0, cos yaw).
float YawOf(V3 d) { return std::atan2(d.x, d.z); }

// ---------------------------------------------------------------------------
// Estado del campo: el de hasta arriba en la pila del administrador de estados
// (FMStateNormal, FMStateEvent, FMStateTalk, ...). Se reconoce por el nombre
// de su clase (RTTI), así no hay que adivinar ids.
// ---------------------------------------------------------------------------

// Gather: recogiendo algo (FMStateGetItem). Tú te quedas quieto, pero ella sigue:
// termina el salto o el camino que llevaba y se queda a tu lado.
// React: el objeto que golpeas reacciona (FMStateGimmickReactMainStream); dura de
// medio décimo a medio segundo por golpe.
enum class FieldState { Unknown, Normal, Event, Fishing, Gather, React, Other };

// En estos estados la gemela se sigue moviendo como siempre.
bool Moving(FieldState s) {
  return s == FieldState::Normal || s == FieldState::Gather || s == FieldState::React;
}

// Réplica de la función del juego que lee el estado actual (deque de punteros,
// dos por bloque). Sin objetos de C++ para poder usar __try.
uint8_t* TopState(uint8_t* sm) {
  __try {
    uint8_t* d = Rd<uint8_t*>(sm, 8);
    if (!d) return nullptr;
    d = Rd<uint8_t*>(d, 0);
    const size_t mapSize = Rd<size_t>(d, 0x10);
    const size_t idx = Rd<size_t>(sm, 0x20);
    uint8_t** map = Rd<uint8_t**>(d, 8);
    uint8_t** block = reinterpret_cast<uint8_t**>(map[(idx >> 1) & (mapSize - 1)]);
    return block[idx & 1];
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

// Nombre RTTI (".?AVFMStateNormal@@") de un objeto con vtable, o nullptr.
const char* ClassName(const uint8_t* obj) {
  __try {
    const uint8_t* vt = Rd<const uint8_t*>(obj, 0);
    const uint8_t* col = Rd<const uint8_t*>(vt - 8, 0);
    if (Rd<uint32_t>(col, 0) != 1) return nullptr;
    const auto* base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    const char* name = reinterpret_cast<const char*>(base + Rd<uint32_t>(col, 12) + 0x10);
    return (name[0] == '.' && name[1] == '?') ? name : nullptr;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

const void* g_lastStateVt = nullptr;
FieldState g_lastState = FieldState::Unknown;

FieldState CurrentState() {
  if (!g_stateMgr) return FieldState::Normal;  // sin detección: siempre "normal"
  uint8_t* sm = *g_stateMgr;
  if (!sm) return FieldState::Unknown;
  uint8_t* st = TopState(sm);
  if (!st) return FieldState::Unknown;
  const void* vt = Rd<const void*>(st, 0);
  if (vt == g_lastStateVt) return g_lastState;
  const char* name = ClassName(st);
  FieldState s = FieldState::Other;
  if (name && std::strcmp(name, ".?AVFMStateNormal@@") == 0) s = FieldState::Normal;
  else if (name && std::strcmp(name, ".?AVFMStateEvent@@") == 0) s = FieldState::Event;
  else if (name && std::strcmp(name, ".?AVFMStateGimmickFishing@@") == 0) s = FieldState::Fishing;
  else if (name && std::strcmp(name, ".?AVFMStateGetItem@@") == 0) s = FieldState::Gather;
  else if (name && std::strcmp(name, ".?AVFMStateGimmickReactMainStream@@") == 0) s = FieldState::React;
  LOG("TwinFollow: estado del campo %s (id %d)", name ? name : "?", Rd<int>(st, 0xC));
  g_lastStateVt = vt;
  g_lastState = s;
  return s;
}

// ---------------------------------------------------------------------------
// La gemela
// ---------------------------------------------------------------------------

uint8_t* g_mgr = nullptr;   // NpcMgr del último cuadro
uint8_t* g_twin = nullptr;  // el NPC que creó el plugin
int g_twinId = -1;
bool g_afterBattle = false;  // la gemela pasó por una pelea: sin bastón (ver EquipTwin)
uint8_t* g_equipTried = nullptr;  // modelo al que ya se le puso el bastón (ver EquipTwin)
FieldState g_state = FieldState::Unknown;
float g_normalTime = 0;     // segundos seguidos en estado normal
bool g_otherTwinLogged = false;
constexpr float kEventHold = 0.5f;   // segundos que se queda al empezar un evento
constexpr float kGoneDelay = 0.5f;   // espera extra si el juego la acaba de borrar
constexpr float kSpawnDelay = 0.1f;  // segundos en estado normal antes de crearla
float g_eventTime = 0;      // segundos desde que empezó el evento con la gemela todavía puesta
V3 g_eventPlayer;           // dónde estaba el jugador al empezar el evento
Bubble g_bubble;
bool g_bubbleLogged = false;
bool g_placePending = false;  // creada durante la carga: ponerla en su lugar en el primer cuadro
bool g_loadSpawn = false;     // creada durante la carga y todavía no hay estado normal
bool g_fishing = false;       // pescando: la pesca pasa por FMStateEvent, pero ella se queda
bool g_inSwap = false;        // dentro del cambio de gemela del taller (no borrar ni recrear los NPCs)

// Movimiento
struct Step {
  V3 p;
  bool air = false;  // el jugador iba en el aire (saltando o cayendo)
};
std::deque<Step> g_trail;   // pasos del jugador que la gemela todavía no recorre (el más viejo primero)
std::deque<V3> g_history;   // últimos pasos del jugador en el suelo (para ponerla atrás al aparecer)
V3 g_twinPos, g_lastPlayer;
bool g_havePlayer = false, g_playerAir = false;
bool g_lastAir = false;     // el último paso que recorrió la gemela fue en el aire
int g_airPhase = 0;         // 0 en el suelo, 1 subiendo, 2 cayendo
V3 g_groundPt;              // último paso en el suelo que pisó (de donde despegó)
bool g_drop = false;
bool g_hop = false;            // brinca por su cuenta (ver WalkBeside)
bool g_playerFidget = false, g_fidgetPending = false;
float g_fidgetTime = 0;        // cortó el salto: va cayendo derecho al suelo
float g_dropY = 0, g_dropVy = 0;
float g_landTime = 1;       // segundos desde que aterrizó
float g_speed = 0, g_playerSpeed = 0, g_yaw = 0, g_idleTime = 0;
int g_motion = -1;
double g_lastDiag = 0;

bool InList(uint8_t* mgr, const uint8_t* npc) {
  auto** b = Rd<uint8_t**>(mgr, kMgrBegin);
  auto** e = Rd<uint8_t**>(mgr, kMgrEnd);
  for (; b && b != e; ++b)
    if (*b == npc) return true;
  return false;
}

// Otro NPC con ese id que no es el nuestro (la gemela que pone el propio mapa).
bool OtherWithId(uint8_t* mgr, int id) {
  auto** b = Rd<uint8_t**>(mgr, kMgrBegin);
  auto** e = Rd<uint8_t**>(mgr, kMgrEnd);
  for (; b && b != e; ++b)
    if (*b != g_twin && Rd<int>(*b, kChrId) == id) return true;
  return false;
}

// Burbuja: la pone si el mapa es bajo el agua y el modelo ya cargó; la quita
// igual que FMPlayer (antes de que el modelo se destruya).
void DetachBubble() {
  if (g_bubble.model && g_effDetach && g_effOwner) {
    if (uint8_t* owner = g_effOwner()) g_effDetach(g_bubble.model, g_bubble.idx, Rd<void*>(owner, 8));
  }
  g_bubble = {};
}

void UpdateBubble() {
  if (!g_bubbleAttach || !g_twin) return;
  uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel);
  if (g_bubble.model && g_bubble.model != model) g_bubble = {};  // otro modelo: el viejo ya no existe
  const bool want = model && g_npcState && g_npcState() == kFieldUnderwater;
  if (!want) {
    if (g_bubble.model) DetachBubble();
    return;
  }
  if (g_bubble.model) return;
  const auto n = (Rd<uintptr_t>(model, kModelEffEnd) - Rd<uintptr_t>(model, kModelEffBegin)) / 8;
  if (n <= static_cast<uintptr_t>(kBubbleEffect)) return;  // efectos todavía no cargan
  g_bubbleAttach(&g_bubble, model, kBubbleEffect, false);
  if (!g_bubbleLogged) {
    g_bubbleLogged = true;
    LOG("TwinFollow: burbuja bajo el agua %s", g_bubble.model ? "puesta" : "no se pudo poner");
  }
}

// Destructor de los NPCs: si es la gemela, primero se quita la burbuja. Y deja de
// ser nuestra ahí mismo: un evento borra a todos y enseguida crea a los suyos, y
// uno podría quedar en la misma memoria y pasar por la gemela.
bool g_twinGone = false;
void* HkNpcDtor(uint8_t* npc, int flags) {
  if (npc && npc == g_twin) {
    if (g_bubble.model) DetachBubble();
    g_twin = nullptr;
    g_twinGone = true;
  }
  return g_origNpcDtor(npc, flags);
}

void HookNpcDtor(uint8_t* npc) {
  static bool tried = false;
  if (tried) return;
  tried = true;
  void* dtor = Rd<void**>(npc, 0)[0];
  MH_STATUS st = MH_CreateHook(dtor, reinterpret_cast<void*>(&HkNpcDtor), reinterpret_cast<void**>(&g_origNpcDtor));
  if (st == MH_OK) st = MH_EnableHook(dtor);
  if (st != MH_OK) {
    LOG("TwinFollow: no se pudo enganchar el destructor de NPC (%s); sin burbuja", MH_StatusToString(st));
    g_bubbleAttach = nullptr;
  }
}

// Lo mismo que hace el juego al borrar un NPC por evento: destructor y fuera
// del vector. Solo cuando nadie recorre la lista (antes del NpcMgr::Update
// original, o desde el estado del campo).
bool RemoveNpc(uint8_t* npc) {
  if (!npc || !g_mgr) return false;
  auto** b = Rd<uint8_t**>(g_mgr, kMgrBegin);
  auto** e = Rd<uint8_t**>(g_mgr, kMgrEnd);
  for (auto** it = b; it && it != e; ++it) {
    if (*it != npc) continue;
    if (npc == g_twin && g_bubble.model) DetachBubble();
    std::memmove(it, it + 1, static_cast<size_t>(e - (it + 1)) * sizeof(*it));
    *reinterpret_cast<uint8_t***>(g_mgr + kMgrEnd) = e - 1;
    auto dtor = reinterpret_cast<void* (*)(uint8_t*, int)>(Rd<void**>(npc, 0)[0]);
    dtor(npc, 1);
    return true;
  }
  return false;
}

void ResetHelp();  // más abajo: deja de ayudar a pegar

void RemoveTwin(const char* why) {
  if (RemoveNpc(g_twin)) LOG("TwinFollow: se quitó a la gemela (%s)", why);
  g_twin = nullptr;
  g_twinGone = false;
  ResetHelp();
}

bool PlayerInAir(uint8_t* player) {
  uint8_t* brain = Rd<uint8_t*>(player, kChrBrain);
  return brain && Rd<uint8_t>(brain, kBrainInAir) != 0;
}

void ResetMotionState() {
  g_trail.clear();
  g_lastAir = false;
  g_airPhase = 0;
  g_drop = false;
  g_hop = false;
  g_landTime = 1;
  g_speed = 0;
  g_idleTime = 0;
  g_motion = -1;
}

// Pone a la gemela donde estaba el jugador hace `dist` de camino, o justo
// atrás de él si todavía no hay rastro.
void Place(uint8_t* player, V3 q) {
  const float dist = static_cast<float>(g_distance.load());
  V3 at = q;
  bool fromHistory = false;
  float acc = 0;
  V3 prev = q;
  for (auto it = g_history.rbegin(); it != g_history.rend(); ++it) {
    const float d = DistXZ(prev, *it);
    if (acc + d >= dist && d > 0) {
      at = prev + (*it - prev) * ((dist - acc) / d);
      fromHistory = true;
      break;
    }
    acc += d;
    prev = *it;
  }
  const float yaw = GetYaw(player);
  if (!fromHistory) {
    // Poquito atrás: lejos podría caer dentro de una pared o de un barranco.
    at = q - V3{std::sin(yaw), 0, std::cos(yaw)} * 40.0f;
  }
  ResetMotionState();
  // Si vas cayendo (teletransporte, saltaste de algo alto) ella cae contigo.
  g_lastAir = !fromHistory && PlayerInAir(player);
  g_twinPos = at;
  g_groundPt = at;
  g_setPos(g_twin, &at.x);
  g_yaw = fromHistory ? YawOf(q - at) : yaw;
  SetYaw(g_twin, g_yaw);
}

void Spawn(uint8_t* mgr, uint8_t* player, int id) {
  uint8_t* npc = g_addNpc(mgr, id, g_npcState ? g_npcState() : -1, 0);
  if (!npc) {
    LOG("TwinFollow: AddNpc(%d) no creó nada", id);
    return;
  }
  g_twin = npc;
  g_twinId = id;
  g_equipTried = nullptr;
  g_afterBattle = false;
  g_bubble = {};
  HookNpcDtor(npc);
  if (g_setColl) g_setColl(npc, false);  // que no te estorbe ni la empujes
  Place(player, GetPos(player));
  LOG("TwinFollow: gemela %d creada (%p) en %.0f %.0f %.0f", id, npc, g_twinPos.x, g_twinPos.y, g_twinPos.z);
}

// "Cold Idle" de Improvements: en la nieve, el jugador tiembla en lugar de hacer la
// espera larga, y ella también. Sin esa DLL (o apagado) hace la de siempre. Se busca de vez en
// cuando, igual que el hielo.
using ColdIdle_t = bool (*)();
ColdIdle_t g_coldIdle = nullptr;
using ColdFace_t = void (*)(void* chr);
ColdFace_t g_coldFace = nullptr;  // la cara de frío, según la animación que lleve puesta
double g_coldLookMs = -1e9;
double g_coldSinceMs = 0;        // cuándo se le puso 2130
float g_coldTime = -1;           // en qué segundo iba 2130 el cuadro anterior
uint8_t* g_coldless = nullptr;   // modelo sin esa animación

bool Cold() {
  if (!Moving(g_state)) return false;  // eventos, menús, pláticas: parada normal
  if (!g_coldIdle) {
    const double now = g_api->NowMs();
    if (now - g_coldLookMs < 2000) return false;
    g_coldLookMs = now;
    if (HMODULE dll = GetModuleHandleW(L"Improvements.dll")) {
      g_coldIdle = reinterpret_cast<ColdIdle_t>(GetProcAddress(dll, "ImprovementsColdIdle"));
      g_coldFace = reinterpret_cast<ColdFace_t>(GetProcAddress(dll, "ImprovementsColdFace"));
    }
    if (!g_coldIdle) return false;
    LOG("TwinFollow: Improvements tiene Cold Idle; la gemela también tiembla en la nieve");
  }
  return g_coldIdle();
}

bool ColdMotion(int motion) { return motion == kMotionCold || motion == kMotionColdLoop; }

// La espera larga que toca ahora: la 60, o en la nieve 2130 y al terminar 2131.
int FidgetMotion(int cur) {
  uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel);
  if (!Cold()) return ColdMotion(cur) ? kMotionIdle : kMotionFidget;
  if (model == g_coldless) return kMotionIdle;
  if (!ColdMotion(cur)) {
    g_coldSinceMs = g_api->NowMs();
    g_coldTime = -1;
    return kMotionCold;
  }
  if (!Rd<void*>(model, kModelAnim)) {
    if (g_api->NowMs() - g_coldSinceMs < 1000) return cur;
    g_coldless = model;
    return kMotionIdle;
  }
  if (cur != kMotionCold) return cur;
  // Se cambia justo antes de que 2130 se detenga (ver Ending en coldidle.cpp).
  const float time = Rd<float>(model, kModelTime), end = Rd<float>(model, kModelEnd);
  const float step = g_coldTime < 0 ? 0 : std::min(time - g_coldTime, 0.1f);  // un tirón no la corta
  g_coldTime = time;
  return Rd<uint8_t>(model, kModelEnded) || (end > 0 && step > 0 && time + step >= end) ? kMotionColdLoop : cur;
}

// g_motion se queda con lo que se pidió (espera larga = 60), aunque se vea la del frío.
void SetMotion(int want) {
  if (!Rd<uint8_t*>(g_twin, kChrModel)) return;  // el modelo todavía no carga
  const int cur = Rd<int>(g_twin, kChrMotion);
  const int motion = want == kMotionFidget ? FidgetMotion(cur) : want;
  // Las del salto no se repiten (el jugador las pone con loop = 0).
  // La de estar parada tampoco: se queda en su último cuadro hasta que se quita.
  const bool loop =
      motion == kMotionIdle || motion == kMotionWalk || motion == kMotionRun || motion == kMotionColdLoop;
  // El bucle del frío entra sin mezcla: empieza igual que como acaba 2130.
  const float blend = motion == kMotionColdLoop ? 0.0f : motion == kMotionIdle || motion == kMotionCold ? 0.2f : 0.15f;
  if (cur != motion) g_setMotion(g_twin, motion, -1, blend, loop, true);
  g_motion = want == kMotionFidget && motion == kMotionIdle ? kMotionIdle : want;
}

void SetAnimSpeed(float s) {
  if (uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel)) std::memcpy(model + kModelAnimSpeed, &s, 4);
}

float RunThreshold(uint8_t* player) {
  uint8_t* brain = Rd<uint8_t*>(player, kChrBrain);
  float v = brain ? Rd<float>(brain, kBrainRunSpeed) * 0.6f : 0;
  if (!(v > 50 && v < 3000)) v = 300;  // valor raro: uno razonable
  return v;
}

// Rastro: un punto cada 15 unidades, y siempre al despegar y al aterrizar
// (para que el salto empiece y acabe donde fue). Regresa si vas en el aire.
bool RecordStep(uint8_t* player, V3 q) {
  const bool air = PlayerInAir(player);
  const V3 last = g_trail.empty() ? g_twinPos : g_trail.back().p;
  if (DistXZ(q, last) >= 15 || std::fabs(q.y - last.y) >= 15 || air != g_playerAir) g_trail.push_back({q, air});
  g_playerAir = air;
  return air;
}

bool Quarrel();
bool g_turningAway = false;

// Parada junto a ti: hacia dónde debe ver. Normalmente hacia ti. Mientras están
// peleadas te da la espalda: gira al detenerse y otra vez solo si te le pones
// enfrente, para que no dé vueltas como trompo si caminas alrededor de ella.
float StandYaw(V3 toPlayer) {
  const float at = YawOf(toPlayer);
  if (!Quarrel()) {
    g_turningAway = false;
    return at;
  }
  const float off = std::fabs(WrapAngle(at - g_yaw));  // 0 = te ve de frente
  if (off < 1.75f) g_turningAway = true;
  else if (off > 3.05f) g_turningAway = false;
  return g_turningAway ? WrapAngle(at + 3.14159265f) : g_yaw;
}

// Hielo de Modern Features: si está prendido y ella pisa hielo, resbala como el
// jugador. Su DLL puede cargar después que esta, así que se busca de vez en
// cuando hasta encontrarla. Sin ella (o vieja, sin la función) no hay hielo.
using IceAt_t = bool (*)(const float* pos, float* startSec, float* slideSec);
IceAt_t g_iceAt = nullptr;
double g_iceLookMs = -1e9;
bool g_iceLogged = false;
float g_iceTop = 0;  // lo más rápido que ha ido (cm/s), como el "top" del jugador

bool OnIce(float* startSec, float* slideSec) {
  if (!g_iceAt) {
    const double now = g_api->NowMs();
    if (now - g_iceLookMs < 2000) return false;
    g_iceLookMs = now;
    if (HMODULE mf = GetModuleHandleW(L"ModernFeatures.dll"))
      g_iceAt = reinterpret_cast<IceAt_t>(GetProcAddress(mf, "ModernFeaturesIceAt"));
    if (!g_iceAt) return false;
    LOG("TwinFollow: Modern Features tiene hielo; la gemela también resbala si está prendido");
  }
  const bool ice = g_iceAt(&g_twinPos.x, startSec, slideSec);
  if (ice && !g_iceLogged) {
    g_iceLogged = true;
    LOG("TwinFollow: la gemela pisa hielo (arranque %.2f s, resbalón %.2f s)", *startSec, *slideSec);
  }
  return ice;
}

// Enemigos que te persiguen: van detrás de tus pasos igual que ella y se le
// enciman. Mientras alguno te persigue, ella camina a tu lado, del lado contrario
// a él. En el administrador de personajes, +0x58/+0x60 = enemigos; su cerebro
// FMBrainEnemy: vt[6] = modo de pensar (0 = normal); vt[28] del enemigo =
// renglón de su tipo, +0x30 = guion que corre al verte, con "tracking" en los
// que persiguen (los quietos no lo traen). Si te está persiguiendo lo dice la
// bandera que sus guiones leen con getIsRange (utility.nut, isRangeInOut): se
// prende al verte y sigue prendida mientras te persigue. Preguntar "¿te ve?"
// (vt[21]) no sirve: falla a ratos aunque te siga.
struct Ray {
  float from[4], dir[4];
};
struct RayHit {
  float at[4];
  uint8_t rest[24];
  bool hit;
  uint8_t pad[7];
};
static_assert(offsetof(RayHit, hit) == 0x28 && sizeof(RayHit) == 0x30);
using Raycast_t = RayHit* (*)(uint8_t* world, RayHit* out, const Ray* ray, float len, uint32_t mask);
GetPtr_t g_charaMgr = nullptr;    // el mismo administrador que g_mgr
GetPtr_t g_worldOwner = nullptr;  // [resultado+0x60] = mundo de colisiones
Raycast_t g_raycast = nullptr;
// Con qué choca el jugador: mapa (1, 2, 4), objetos (8) y orillas (0x100). El
// juego usa esta misma máscara. La de la cámara (0x85) no ve cercas ni piedras.
constexpr uint32_t kSolid = 0x10F;
constexpr size_t kMgrEnemies = 0x58, kEnemyActive = 0xDC;
constexpr size_t kVtThinkMode = 6, kVtEnemyKind = 28, kKindSeenScript = 0x30;
uint32_t g_chasingOff = 0;  // byte del cerebro: te persigue (getIsRange)
constexpr float kChaseRange = 1500;  // más lejos no estorba
constexpr float kBeside = 110;       // de ti a ella, de lado
constexpr double kChaseHoldMs = 1500;  // sigue a tu lado un rato después
const void* g_enemyBrainVt = nullptr;
bool g_chaseOff = false;  // algo no cuadró: siempre detrás
double g_chasedMs = -1e9;
V3 g_chaserPos;
float g_side = 0;  // de qué lado tuyo va (±1; 0 = sin decidir)
bool g_beside = false, g_noRoomLogged = false;
constexpr float kBody = 25;          // medio cuerpo
constexpr float kHopMax = 145;       // más alto que esto es pared
constexpr float kGravity = 2500;
float g_hopVy = 0;
bool g_hopWithYou = false;    // copia tu salto: sube y baja lo mismo que tú
bool g_playerHopDone = false; // ya brincó con este salto tuyo
float g_hopBase = 0;          // altura de donde despegó
float g_playerGroundY = 0;    // último piso que pisaste
V3 g_playerDir;               // hacia dónde vas (0 = parada)
double g_spotOkMs = -1e9, g_stuckMs = 0, g_besideRetryMs = -1e9;
int g_hopLogs = 0;

bool IsEnemyBrain(const uint8_t* brain) {
  const void* vt = Rd<const void*>(brain, 0);
  if (vt == g_enemyBrainVt) return true;
  if (g_enemyBrainVt) return false;
  const char* name = ClassName(brain);
  if (!name || std::strcmp(name, ".?AVFMBrainEnemy@@") != 0) return false;
  // Modo de pensar: mov eax, [rcx+campo]; ret.
  const auto* f = static_cast<const uint8_t*>(static_cast<void* const*>(vt)[kVtThinkMode]);
  if (f[0] != 0x8B || f[1] != 0x81 || f[6] != 0xC3) {
    g_chaseOff = true;
    LOG("TwinFollow: el cerebro de los enemigos no es como se esperaba; si te persiguen, ella sigue detrás");
    return false;
  }
  g_enemyBrainVt = vt;
  return true;
}

// El enemigo más cercano que te persigue.
bool FindChaser(V3 q, V3* at) {
  if (g_chaseOff || !g_chasingOff || !g_charaMgr || !g_mgr || g_charaMgr() != g_mgr) return false;
  auto** b = Rd<uint8_t**>(g_mgr, kMgrEnemies);
  auto** e = Rd<uint8_t**>(g_mgr, kMgrEnemies + 8);
  float best = kChaseRange;
  bool found = false;
  for (; b && b < e; ++b) {
    uint8_t* en = *b;
    if (!en || !en[kEnemyActive] || !Rd<uint8_t*>(en, kChrModel)) continue;
    uint8_t* brain = Rd<uint8_t*>(en, kChrBrain);
    if (!brain || !IsEnemyBrain(brain) || !Rd<uint8_t>(brain, g_chasingOff)) continue;
    void** vt = Rd<void**>(brain, 0);
    if (reinterpret_cast<int (*)(uint8_t*)>(vt[kVtThinkMode])(brain) != 0) continue;
    const V3 p = GetPos(en);
    const float d = DistXZ(p, q);
    if (d >= best || std::fabs(p.y - q.y) > 400) continue;
    const uint8_t* kind = reinterpret_cast<uint8_t* (*)(uint8_t*)>(Rd<void**>(en, 0)[kVtEnemyKind])(en);
    const char* script = kind ? Rd<const char*>(kind, kKindSeenScript) : nullptr;
    if (!script || !std::strstr(script, "tracking")) continue;
    best = d;
    *at = p;
    found = true;
  }
  return found;
}

// Distancia al primer choque con el mapa, o -1 si no hay.
float RayDistance(V3 from, V3 dir, float len) {
  uint8_t* owner = g_worldOwner();
  uint8_t* world = owner ? Rd<uint8_t*>(owner, 0x60) : nullptr;
  if (!world) return -1;
  alignas(16) Ray ray{{from.x, from.y, from.z, 0}, {dir.x, dir.y, dir.z, 0}};
  alignas(16) RayHit hit{};
  g_raycast(world, &hit, &ray, len, kSolid);
  if (!hit.hit) return -1;
  return std::sqrt((hit.at[0] - from.x) * (hit.at[0] - from.x) + (hit.at[1] - from.y) * (hit.at[1] - from.y) +
                   (hit.at[2] - from.z) * (hit.at[2] - from.z));
}

// Su lugar a tu lado, del lado contrario al enemigo: sin pared entre tú y ella,
// y con piso casi a tu altura. Si de ese lado no cabe, del otro; si en ninguno,
// se queda detrás. base = la altura del piso donde vas (saltando, de donde
// despegaste). keepSide: no probar del otro lado.
bool SideSpot(uint8_t* player, V3 q, float base, bool keepSide, V3* out) {
  if (!g_raycast || !g_worldOwner) return false;
  const float yaw = GetYaw(player);
  const V3 fwd{std::sin(yaw), 0, std::cos(yaw)}, right{std::cos(yaw), 0, -std::sin(yaw)};
  const V3 toEnemy = g_chaserPos - q, toTwin = g_twinPos - q;
  const float lean = toEnemy.x * right.x + toEnemy.z * right.z;
  if (std::fabs(lean) > 60) g_side = lean > 0 ? -1.0f : 1.0f;  // muy pegado al centro: no cambia
  else if (g_side == 0) g_side = toTwin.x * right.x + toTwin.z * right.z >= 0 ? 1.0f : -1.0f;
  for (const float s : {g_side, -g_side}) {
    if (keepSide && s != g_side) break;
    V3 p = q + right * (s * kBeside) - fwd * 20;
    const V3 chest{q.x, base + 50, q.z};
    const V3 to = V3{p.x, base + 50, p.z} - chest;
    const float len = std::hypot(to.x, to.z);
    if (RayDistance(chest, to * (1 / len), len + 30) >= 0) continue;  // pared
    const float down = RayDistance({p.x, base + 80, p.z}, {0, -1, 0}, 250);
    if (down < 0 || std::fabs(80 - down) > 60) continue;  // sin piso, o un escalón
    p.y = base + 80 - down;
    g_side = s;
    *out = p;
    return true;
  }
  return false;
}

// Choque enfrente de un punto, con el ancho del cuerpo: distancia, o -1.
float FrontHit(V3 at, V3 dir, float height, float len) {
  float best = -1;
  for (const float side : {-18.0f, 18.0f}) {
    const float d = RayDistance({at.x + dir.z * side, at.y + height, at.z - dir.x * side}, dir, len);
    if (d >= 0 && (best < 0 || d < best)) best = d;
  }
  return best;
}

// Obstáculo enfrente (no una subida ni escalones, que se caminan): distancia, o -1.
float Obstacle(V3 at, V3 dir, float len, float height = 30) {
  const float low = FrontHit(at, dir, height, len);
  if (low < 0) return -1;
  const float high = FrontHit(at, dir, height + 25, low + 60);
  return high >= 0 && high - low >= 15 ? -1 : low;
}

// Cuánto hay que subir para librar el obstáculo que está a "dist", o -1 si es pared.
float ClearHeight(V3 at, V3 dir, float dist) {
  for (float h = 55; h <= kHopMax; h += 25)
    if (FrontHit(at, dir, h, dist + 60) < 0) return h;
  return -1;
}

void StartHop(float vy, bool withYou) {
  g_hop = true;
  g_hopVy = vy;
  g_hopWithYou = withYou;
  g_hopBase = g_twinPos.y;
}

// Un cuadro caminando a tu lado hacia spot, chocando con lo mismo que tú: brinca
// lo que se puede brincar, brinca contigo si saltas y no atraviesa lo demás.
// Regresa true si aterrizó en este cuadro.
bool WalkBeside(V3 q, V3 spot, bool air, float dt, double now) {
  V3 to{spot.x - g_twinPos.x, 0, spot.z - g_twinPos.z};
  const float d = std::hypot(to.x, to.z);
  to = d > 0.001f ? to * (1 / d) : V3{};
  // Hacia dónde va de verdad: ya en su lugar, hacia donde vas tú.
  const bool withPlayer = d < 60 && g_playerSpeed > 100 && (g_playerDir.x != 0 || g_playerDir.z != 0);
  const V3 ahead = withPlayer ? g_playerDir : to;

  if (!air) g_playerHopDone = false;
  if (air && !g_playerHopDone && q.y > g_playerGroundY + 8) {
    g_playerHopDone = true;
    if (!g_hop && d < 200 && q.y < g_playerGroundY + 80) StartHop(0, true);
  }
  if (!g_hop && g_speed > 60 && (ahead.x != 0 || ahead.z != 0)) {
    const float hit = Obstacle(g_twinPos, ahead, g_speed * 0.3f + 40);
    const float h = hit >= 0 ? ClearHeight(g_twinPos, ahead, hit) : -1;
    if (h > 0) {
      // Despega a tiempo para ir ya a esa altura cuando llegue.
      const float vy = std::sqrt(2 * kGravity * (h + 15));
      const float reach = (vy - std::sqrt(vy * vy - 2 * kGravity * h)) / kGravity;
      if (hit - kBody <= g_speed * reach + 5) {
        StartHop(vy, false);
        if (g_hopLogs++ < 20) LOG("TwinFollow: a tu lado, brinca un obstáculo (alto %.0f, a %.0f)", h, hit);
      }
    }
  }

  // Avance, sin meterse en lo que tiene enfrente.
  float step = std::min(d, g_speed * dt);
  if (step > 0.001f) {
    const float hit = Obstacle(g_twinPos, to, step + kBody, g_hop ? 5.0f : 30.0f);
    if (hit >= 0) step = std::clamp(hit - kBody, 0.0f, step);
  }
  const V3 next = g_twinPos + to * step;
  float down = RayDistance({next.x, g_twinPos.y + 50, next.z}, {0, -1, 0}, 1000);
  const bool hole = down < 0;  // sin piso: no avanza
  if (hole) down = RayDistance({g_twinPos.x, g_twinPos.y + 50, g_twinPos.z}, {0, -1, 0}, 1000);
  else g_twinPos.x = next.x, g_twinPos.z = next.z;
  const float floor = down < 0 ? (g_hop ? g_hopBase : g_twinPos.y) : g_twinPos.y + 50 - down;
  if (d > 40 && g_speed > 60 && !g_hop && (hole || step < g_speed * dt * 0.2f)) g_stuckMs += dt * 1000;
  else g_stuckMs = 0;
  if (g_stuckMs > 250) {  // pared o barranco: mejor detrás, por donde pasaste
    g_stuckMs = 0;
    g_besideRetryMs = now + 1000;
  }

  if (!g_hop) {
    if (g_twinPos.y - floor > 45) {  // se acabó el piso: cae
      StartHop(0, false);
      return false;
    }
    const float rate = std::max(400.0f, g_speed * 1.5f) * dt;
    g_twinPos.y += std::clamp(floor - g_twinPos.y, -rate, rate);
    return false;
  }
  const float y0 = g_twinPos.y;
  if (g_hopWithYou && air) {
    g_twinPos.y = g_hopBase + (q.y - g_playerGroundY);
    g_hopVy = (g_twinPos.y - y0) / dt;
  } else {
    g_hopWithYou = false;
    g_hopVy -= kGravity * dt;
    g_twinPos.y += g_hopVy * dt;
  }
  if (g_hopVy > 0) {
    g_twinPos.y = std::max(g_twinPos.y, floor);  // subida
    return false;
  }
  if (g_twinPos.y > floor) return false;
  g_twinPos.y = floor;
  g_hop = false;
  g_groundPt = g_twinPos;
  return true;
}

// De tu lado a detrás de ti: se une a tu rastro en el paso más reciente al que
// llega derecho sin atravesar nada (o en el más cercano).
void RejoinTrail() {
  size_t pick = g_trail.size(), nearest = g_trail.size();
  float best = 1e9f;
  for (size_t i = g_trail.size(); i-- > 0;) {
    const Step& st = g_trail[i];
    const float d = DistXZ(st.p, g_twinPos);
    if (st.air) continue;
    if (d < best) best = d, nearest = i;
    if (d < 1 || std::fabs(st.p.y - g_twinPos.y) > 80) continue;
    const V3 dir{(st.p.x - g_twinPos.x) / d, 0, (st.p.z - g_twinPos.z) / d};
    if (Obstacle(g_twinPos, dir, d) >= 0) continue;
    pick = i;
    break;
  }
  if (pick == g_trail.size()) pick = nearest;
  if (pick < g_trail.size()) g_trail.erase(g_trail.begin(), g_trail.begin() + static_cast<ptrdiff_t>(pick));
}

// Largo del camino gemela -> rastro -> jugador.
float PathLength(V3 q) {
  float path = 0;
  V3 prev = g_twinPos;
  for (const Step& st : g_trail) {
    path += DistXZ(prev, st.p);
    prev = st.p;
  }
  return path + DistXZ(prev, q);
}

// Cada cuadro en estado normal, después de que los NPCs se actualizaron.
void Drive(uint8_t* player, float dt) {
  const float dist = static_cast<float>(g_distance.load());
  const V3 q = GetPos(player);

  if (g_placePending) {  // creada durante la carga: ya sabemos dónde quedaste
    g_placePending = false;
    g_history.clear();
    Place(player, q);
    g_lastPlayer = q;
    g_havePlayer = true;
    return;
  }
  // Jugador: velocidad y saltos grandes (teletransporte, viaje rápido).
  if (g_havePlayer) {
    const float jump = DistXZ(q, g_lastPlayer);
    if (jump > 600 || std::fabs(q.y - g_lastPlayer.y) > 600) {
      g_lastPlayer = q;
      Place(player, q);
      LOG("TwinFollow: el jugador saltó %.0f; la gemela aparece junto a él", jump);
      return;
    }
    const float ps = jump / dt;
    g_playerDir = jump > 1 ? V3{(q.x - g_lastPlayer.x) / jump, 0, (q.z - g_lastPlayer.z) / jump} : V3{};
    g_playerSpeed += (ps - g_playerSpeed) * std::min(1.0f, dt * 8);
  }
  g_lastPlayer = q;
  g_havePlayer = true;

  const bool air = RecordStep(player, q);

  if (!air) g_playerGroundY = q.y;

  const float straight = DistXZ(g_twinPos, q);
  // A tu lado no sigue el rastro (solo lo guarda por si regresa detrás): contarlo
  // de ida y vuelta la daba por perdida y la reaparecía en plena persecución.
  float path = g_beside ? straight : PathLength(q);

  if (path > 2500 || straight > 1800 || g_trail.size() > 800) {
    Place(player, q);
    LOG("TwinFollow: se quedó muy atrás (camino %.0f); aparece junto al jugador", path);
    return;
  }
  // ¿Va a medio salto? Ya pasó por el punto donde despegó el jugador y todavía
  // no llega a donde aterrizó.
  bool inAir = g_lastAir;
  // Si te detuviste a media carrera de un salto, el punto donde caíste está
  // pegado a ti: si terminara el salto hasta ahí, te atravesaría. Ya cerca de
  // ti, corta el salto y cae derecho al suelo donde va. La altura del suelo
  // sale de entre donde despegó y donde caíste (como en una rampa).
  if (inAir && !g_drop && path < dist * 0.75f) {
    while (!g_trail.empty() && g_trail.front().air) g_trail.pop_front();
    float groundY = g_groundPt.y;
    if (!g_trail.empty()) {
      const V3 land = g_trail.front().p;
      const float a = DistXZ(g_groundPt, g_twinPos), b = DistXZ(g_twinPos, land);
      if (a + b > 0.01f) groundY = g_groundPt.y + (land.y - g_groundPt.y) * (a / (a + b));
    }
    g_drop = true;
    g_dropY = groundY;
    g_dropVy = 0;
    g_lastAir = false;
    g_speed = 0;
    inAir = false;
  }
  // Si regresaste hacia ella, no recorre todo el rastro de ida y vuelta.
  if (!inAir && !g_beside && straight < dist * 0.7f && path > straight + dist) {
    g_trail.clear();
    path = straight;
  }
  // ¿Te persigue un enemigo? Entonces a tu lado (ver FindChaser).
  const double now = g_api->NowMs();
  V3 spot;
  bool beside = false;
  // Solo si ya va cerca (camina derecho a su lugar, sin seguir tu rastro):
  // corriendo va a unos 400 detrás.
  if (!inAir && !g_drop && (!air || g_beside) && straight < (g_beside ? 900 : 600)) {
    if (FindChaser(q, &g_chaserPos)) g_chasedMs = now;
    const bool chased = now - g_chasedMs < kChaseHoldMs && now >= g_besideRetryMs;
    const float base = air || g_hop ? g_playerGroundY : q.y;
    // Mientras va de un lado, un obstáculo que solo pasa no la cambia de lugar.
    const bool holding = g_beside && now - g_spotOkMs < 400;
    if (chased || g_hop) {
      beside = SideSpot(player, q, base, holding, &spot);
      if (beside) {
        g_spotOkMs = now;
      } else if (g_beside && (holding || g_hop)) {
        const float yaw = GetYaw(player);
        spot = {q.x + std::cos(yaw) * g_side * kBeside, base, q.z - std::sin(yaw) * g_side * kBeside};
        beside = true;
      }
    }
    // Para salir de detrás de ti: que no haya una pared de por medio.
    if (beside && !g_beside) {
      const V3 to{spot.x - g_twinPos.x, 0, spot.z - g_twinPos.z};
      const float d = std::hypot(to.x, to.z);
      if (d > 1 && RayDistance({g_twinPos.x, g_twinPos.y + kHopMax, g_twinPos.z}, to * (1 / d), d) >= 0) beside = false;
    }
    if (chased && !beside && !g_noRoomLogged) {
      g_noRoomLogged = true;
      LOG("TwinFollow: te persigue un enemigo pero a tu lado no hay lugar (pared o desnivel); va detrás");
    }
  }
  if (beside != g_beside) {
    g_beside = beside;
    if (beside) LOG("TwinFollow: te persigue un enemigo; la gemela camina a tu lado");
    else LOG("TwinFollow: la gemela vuelve detrás de ti");
    g_stuckMs = 0;
    if (!beside) {
      g_side = 0;
      g_noRoomLogged = false;
      if (g_hop) {  // que termine de caer
        const float down = RayDistance({g_twinPos.x, g_twinPos.y + 50, g_twinPos.z}, {0, -1, 0}, 1000);
        g_hop = false;
        g_drop = true;
        g_dropY = down < 0 ? g_hopBase : g_twinPos.y + 50 - down;
        g_dropVy = 0;
      }
      RejoinTrail();
      path = PathLength(q);
    }
  }

  // Velocidad: un resorte hacia "dist" detrás de ti, con aceleración limitada.
  // En el aire no se frena ni se detiene: termina el salto hasta el suelo.
  const float excess = path - dist;
  float move = 0;
  if (beside) {
    // Al paso tuyo, más lo que le falte para llegar a su lugar. Del rastro
    // guarda lo último, por si tiene que volver detrás de ti.
    while (g_trail.size() > 40) g_trail.pop_front();
    const float d = DistXZ(g_twinPos, spot);
    const float vmax = std::clamp(g_playerSpeed * 1.3f, 250.0f, 1300.0f);
    const float target = d < 3 ? 0.0f : std::min(vmax, g_playerSpeed + d * 4);
    g_speed += std::clamp(target - g_speed, -2500 * dt, 1500 * dt);
  } else if (g_drop) {
    move = 0;
  } else if (inAir) {
    g_speed = std::max(g_speed, 200.0f);
    move = g_speed * dt;
  } else {
    const float vmax = std::clamp(g_playerSpeed * 1.2f, 250.0f, 1200.0f);
    const float target = straight < dist * 0.7f ? 0.0f : std::clamp(excess * 3.5f, 0.0f, vmax);
    float accel = target > g_speed ? 1500.0f : 2500.0f;
    float limit = excess;  // sin hielo se detiene justo a su distancia
    float startSec = 0, slideSec = 0;
    g_iceTop = std::max(g_iceTop, g_speed);
    const bool ice = OnIce(&startSec, &slideSec);
    if (ice) {
      // Como el jugador: llega a su máximo en startSec y tarda slideSec en frenar.
      // Al frenar se puede pasar de su distancia, pero no encimársete.
      const float top = std::clamp(g_iceTop, 400.0f, 1200.0f);
      accel = top / std::max(target > g_speed ? startSec : slideSec, 0.05f);
      limit = path - 60;
    }
    g_speed += std::clamp(target - g_speed, -accel * dt, accel * dt);
    move = std::min(g_speed * dt, std::max(0.0f, limit));
    if (ice && move <= 0) g_speed = 0;  // ya no tiene a dónde resbalar
  }

  // Avanzar por el rastro. Un aterrizaje corta el avance del cuadro.
  const V3 before = g_twinPos;
  bool landed = false;
  if (beside) landed = WalkBeside(q, spot, air, dt, now);
  if (g_drop) {  // caída del salto cortado
    g_dropVy += 2500.0f * dt;
    g_twinPos.y -= g_dropVy * dt;
    if (g_twinPos.y <= g_dropY || g_twinPos.y - g_dropY > 1000) {
      g_twinPos.y = g_dropY;
      g_drop = false;
      g_groundPt = g_twinPos;
      landed = true;
    }
  }
  while (move > 0.001f) {
    const V3 next = g_trail.empty() ? q : g_trail.front().p;
    const float d = DistXZ(g_twinPos, next);
    if (d <= move) {
      g_twinPos = next;
      move -= d;
      if (g_trail.empty()) break;
      const bool wasAir = g_lastAir;
      g_lastAir = g_trail.front().air;
      g_trail.pop_front();
      if (!g_lastAir) g_groundPt = g_twinPos;
      if (wasAir && !g_lastAir) {
        landed = true;
        break;
      }
    } else {
      const V3 to = g_twinPos + (next - g_twinPos) * (move / d);
      // Hacia el punto donde despegaste: a ras del suelo. El salto empieza
      // hasta llegar ahí; si se detiene antes, se queda en el piso.
      const bool takeoff = !g_lastAir && !g_trail.empty() && g_trail.front().air;
      g_twinPos = {to.x, takeoff ? g_twinPos.y : to.y, to.z};
      move = 0;
    }
  }
  // Saltos en el lugar (solo vertical): los pasos quedan uno encima de otro y
  // se recorren sin avanzar; que no se quede a media altura.
  while (!beside && !g_drop && !g_trail.empty() && DistXZ(g_twinPos, g_trail.front().p) < 0.001f &&
         (g_lastAir || g_trail.front().air)) {
    g_twinPos = g_trail.front().p;
    const bool wasAir = g_lastAir;
    g_lastAir = g_trail.front().air;
    g_trail.pop_front();
    if (!g_lastAir) g_groundPt = g_twinPos;
    if (wasAir && !g_lastAir) landed = true;
  }
  const float moved = DistXZ(before, g_twinPos);
  const float v = moved / dt;
  if (moved > 0.01f || std::fabs(g_twinPos.y - before.y) > 0.01f) g_setPos(g_twin, &g_twinPos.x);

  // Hacia dónde ve: hacia donde camina; parada, poco a poco hacia ti (o de
  // espaldas, ver StandYaw).
  float want = g_yaw, rate = 0;
  if (moved > 0.3f) {
    want = YawOf(g_twinPos - before);
    rate = 12;
  } else if (g_idleTime > 0.4f && straight > 1 && straight < 500) {
    want = StandYaw(q - g_twinPos);
    rate = 4;
  }
  if (rate > 0) {
    const float diff = WrapAngle(want - g_yaw);
    g_yaw = WrapAngle(g_yaw + std::clamp(diff, -rate * dt, rate * dt));
    SetYaw(g_twin, g_yaw);
  }

  // Animación. En el aire, la del salto del jugador: despegue, y al empezar a
  // bajar, cayendo; al tocar el suelo, aterrizaje.
  const bool nowAir = g_lastAir || g_drop || g_hop;
  g_landTime += dt;
  if (landed) {
    g_airPhase = 0;
    g_landTime = 0;
    SetMotion(kMotionLand);
    SetAnimSpeed(1.0f);
  } else if (nowAir) {
    if (g_airPhase == 0) {
      g_airPhase = 1;
      SetMotion(kMotionJump);
    } else if (g_airPhase != 2 && g_twinPos.y < before.y - 0.01f) {
      g_airPhase = 2;
      SetMotion(kMotionFall);
    }
    SetAnimSpeed(1.0f);
  }
  const float runAt = RunThreshold(player);
  g_idleTime = v < 8 ? g_idleTime + dt : 0;
  // Cuando tu personaje hace su animación de estar parada, ella también (si
  // está parada), un poquito después de ti.
  const int playerMotion = Rd<int>(player, kChrMotion);
  const bool playerCold = ColdMotion(playerMotion);  // en bucle: se le une cuando se pare
  const bool playerFidget = playerMotion == kMotionFidget || playerCold;
  if (playerFidget && (playerCold || !g_playerFidget)) g_fidgetPending = true;
  if (!playerFidget) g_fidgetPending = false;
  g_playerFidget = playerFidget;
  // Por velocidad, como el jugador (con un poco de histéresis). Parada, deja
  // ver el aterrizaje un momento.
  if (!landed && !nowAir && !(g_motion == kMotionLand && g_landTime < 0.25f && v < 8)) {
    int motion = g_motion;
    if (g_idleTime > 0.08f) motion = kMotionIdle;
    else if (v >= 8) {
      if (g_motion == kMotionRun) motion = v < runAt * 0.85f ? kMotionWalk : kMotionRun;
      else motion = v >= runAt ? kMotionRun : kMotionWalk;
    }
    if (motion < 0 || motion == kMotionJump || motion == kMotionFall) motion = v >= 8 ? kMotionWalk : kMotionIdle;
    if (motion == kMotionIdle || motion == kMotionFidget) {
      if (g_motion == kMotionFidget) {
        // Hasta que termine (o de inmediato si su modelo no la tiene).
        uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel);
        g_fidgetTime += dt;
        const bool done = g_fidgetTime > 0.15f && !ColdMotion(Rd<int>(g_twin, kChrMotion)) &&
                          (!model || !Rd<void*>(model, kModelAnim) || Rd<uint8_t>(model, kModelEnded) != 0);
        motion = done ? kMotionIdle : kMotionFidget;
      } else if (g_fidgetPending && g_idleTime > 0.3f) {
        g_fidgetPending = false;
        g_fidgetTime = 0;
        motion = kMotionFidget;
      } else {
        motion = kMotionIdle;
      }
    }
    SetMotion(motion);
    if (motion == kMotionWalk) SetAnimSpeed(std::clamp(v * 0.01f * 0.58f, 0.6f, 1.8f));
    else if (motion == kMotionRun) SetAnimSpeed(std::clamp(v * 0.01f * 0.14f, 1.0f, 1.8f));
    else SetAnimSpeed(Rd<int>(g_twin, kChrMotion) == kMotionCold ? kColdSpeed : 1.0f);
  }

  if (g_api->diagnostics) {
    if (now - g_lastDiag > 2000) {
      g_lastDiag = now;
      LOG("TwinFollow: dt %.4f jugador %.0f %.0f %.0f (%.0f u/s, yaw %.2f) gemela %.0f %.0f %.0f v %.0f "
          "camino %.0f rastro %zu motion %d correr>=%.0f aire %d/%d persigue %.1f s",
          dt, q.x, q.y, q.z, g_playerSpeed, GetYaw(player), g_twinPos.x, g_twinPos.y, g_twinPos.z, v, path,
          g_trail.size(), Rd<int>(g_twin, kChrMotion), runAt, air ? 1 : 0, g_lastAir ? 1 : 0,
          std::min((now - g_chasedMs) / 1000, 99.0));
    }
  }
}

// ---------------------------------------------------------------------------
// Ayudar a romper los objetos con barra de vida (FMGimmickItemDMultiple)
//
// El ataque del jugador son pasos (empieza, enlace, ciclo..., cierre) y cada paso
// es una función de macro_attacking.nut que recibe el id del personaje: pone la
// animación, los sonidos, los gestos y los efectos. Las de Lydie son wandAttack_*
// (el bastón: ver EquipTwin) y las de Suelle kickAttack_*, así que la otra
// gemela corre las suyas con su propio id. Un paso termina cuando su cola de
// comandos se vacía, igual que lo revisa el cerebro del jugador.
//
// El juego pide todo eso desde dos lugares, y aquí se usan los mismos para no
// tocar los scripts ni la interfaz desde otro hilo: los pasos, desde el cerebro
// del jugador (HkUserMode); el golpe, desde la revisión del golpe del jugador
// (HkHitWindow).
//
// El primer golpe y el último siempre son tuyos: ella no baja la vida a menos de
// 1. Los objetos de tipo 0x11 dan cosas por cada golpe (tantas como el daño del
// último), así que lo que quita ella se suma a tu siguiente golpe.
//
// No ayuda mientras están peleadas: de EVENT_MM10_300 a EVENT_MM10_430.
// ---------------------------------------------------------------------------

struct GameString {  // std::string de MSVC, en su forma larga (solo la leen)
  const char* ptr;
  void* pad;
  size_t size, cap;
};
using RunScript_t = int (*)(void* mgr, const GameString* name, int modelId);
using QueueLeaf_t = uint8_t* (*)(uint8_t* ev);
using QueueEmpty_t = bool (*)(uint8_t* queue);
using Damage_t = void (*)(uint8_t* obj, int n);
using UserMode_t = uint64_t (*)(void* self, uint8_t* brain, float dt, float yaw);
using HitWindow_t = bool (*)(uint8_t* player);

std::atomic<bool> g_helpEnabled{true};
RunScript_t g_runScript = nullptr;
void* const* g_scriptMgr = nullptr;
QueueLeaf_t g_queueLeaf = nullptr;
QueueEmpty_t g_queueEmpty = nullptr;
uint8_t* const* g_gimMgr = nullptr;  // +0x18/+0x20: vector de objetos del mapa
Damage_t g_origDamage = nullptr;
UserMode_t g_origUserMode = nullptr;
HitWindow_t g_origHitWindow = nullptr;
bool g_helpReady = false;
const uint8_t* g_seen = nullptr;  // tabla de eventos vistos (un byte por evento)
int g_quarrelFrom = -1, g_quarrelTo = -1;

constexpr size_t kModelId = 0x5F4, kChrQueue = 0x50, kChrQueueAlt = 0x70;
constexpr size_t kGimBody = 0x18, kGimType = 0x38, kGimPos = 0xD0;
constexpr size_t kGimHp = 0x140, kGimMaxHp = 0x144, kGimLastDmg = 0x148;
constexpr int kGimPerHit = 0x11, kGimAtEnd = 0x13;  // da cosas por golpe / al romperse
constexpr size_t kVtGimBodyChr = 0xB8, kVtAttacking = 0x140, kVtAttackType = 0x148;
// Paso del ataque del jugador (FMBrainUser+0x1BC).
constexpr int kAtkStart = 0, kAtkJoint = 2, kAtkLoop = 3, kAtkFinish = 4;

enum class Help { None, Walk, Attack };
enum class AtkStep { Start, Joint, Loop, End, LoopEnd, Finish };
Help g_help = Help::None;
AtkStep g_step = AtkStep::Start;
uint8_t* g_helpTwin = nullptr;  // la gemela que está ayudando
uint8_t* g_helpObj = nullptr;   // el último objeto que golpeaste
double g_lastHitMs = -1e9;
int g_hits = 0;                 // golpes tuyos seguidos a ese objeto
V3 g_helpSpot;
float g_helpTime = 0;           // segundos caminando hacia el objeto
const char* g_wantScript = nullptr;  // paso pedido, todavía sin correr
double g_wantMs = 0;
float g_stepTime = 0;           // segundos desde que corrió el paso
bool g_stepHit = false, g_wantHit = false, g_ownDamage = false;
int g_twinHits = 0;
bool g_broke = false;           // el objeto se rompió mientras ella atacaba
bool g_scriptsFail = false;
std::vector<std::pair<uint8_t*, int>> g_owed;  // objeto -> daño de ella que falta sumar a tu golpe

uint8_t* g_spotObj = nullptr;   // para cuál objeto es ese lugar

void ResetHelp() {
  g_help = Help::None;
  g_helpTwin = nullptr;
  g_wantScript = nullptr;
  g_wantHit = false;
  g_broke = false;
}

bool Quarrel() {
  if (!g_seen) return false;
  const bool now = g_seen[g_quarrelFrom] && !g_seen[g_quarrelTo];
  static int logged = -1;
  if (logged != (now ? 1 : 0)) {
    logged = now ? 1 : 0;
    if (now) LOG("TwinFollow: están peleadas (capítulo 10); la otra gemela te da la espalda y no ayuda a pegar");
  }
  return now;
}

bool GimmickExists(const uint8_t* obj) {
  uint8_t* mgr = *g_gimMgr;
  if (!mgr || !obj) return false;
  auto** b = Rd<uint8_t**>(mgr, 0x18);
  auto** e = Rd<uint8_t**>(mgr, 0x20);
  for (; b && b != e; ++b)
    if (*b == obj) return true;
  return false;
}

// Vida del objeto, o 0 si ya no existe, ya se rompió o no es de los de barra.
int HelpHp() {
  if (!GimmickExists(g_helpObj)) return 0;
  const int type = Rd<int>(g_helpObj, kGimType);
  if (type != kGimPerHit && type != kGimAtEnd) return 0;
  return Rd<int>(g_helpObj, kGimHp);
}

// Paso del ataque en el que va el jugador, o -1.
int PlayerAttack(uint8_t* player) {
  uint8_t* brain = Rd<uint8_t*>(player, kChrBrain);
  if (!brain) return -1;
  auto vt = Rd<uint8_t*>(brain, 0);
  if (Rd<int (*)(uint8_t*)>(vt, kVtAttacking)(brain) != 1) return -1;
  return Rd<int (*)(uint8_t*)>(vt, kVtAttackType)(brain);
}

void RunScript(const char* name, int modelId) {
  void* mgr = *g_scriptMgr;
  if (!mgr) return;
  const GameString s{name, nullptr, std::strlen(name), 31};
  g_runScript(mgr, &s, modelId);
}

bool TwinScriptDone() {
  uint8_t* alt = Rd<uint8_t*>(g_twin, kChrQueueAlt);
  return g_queueEmpty(alt ? g_queueLeaf(alt) : g_twin + kChrQueue);
}

// El bastón de Lydie: la animación solo hace visible el arma que el modelo ya
// tiene puesta (escondida). A la jugadora se la pone EquipFieldWeapon al crearla o
// al cambiar de gemela; a un NPC nadie. Aquí se hace lo mismo con la gemela: su
// arma equipada, en su modelo. Suelle pega a patadas y no la necesita.
//
// El modelo de cada gemela es uno solo (la reserva de modelos 0 a 5) y la pelea
// usa el mismo: le cambia el arma por otra metida en la escena de la pelea, que
// en el campo no se dibuja. A la jugadora el juego se la vuelve a poner al
// regresar al campo (ResumeField) y al cerrar el menú (EquipFieldWeapon; pudo
// cambiar de arma). Al cerrar el menú se le vuelve a poner a la gemela también.
// Después de una pelea NO: ponérselo a ese modelo hacía tronar el juego al sacar
// el bastón para pegar (exe+0x6E7DB6, en el dibujo), probado dos veces, un rato
// después y justo junto con el de la jugadora. La jugadora recibe un modelo
// recién sacado de la reserva; la gemela se queda con el que soltó la pelea. Así
// que pega sin bastón hasta que se vuelve a crear (otro mapa, cambio de gemela).
// Equipar quita antes el arma anterior.
using Member_t = uint8_t* (*)(int id);
using EquipItem_t = void* (*)(uint8_t* member, int slot);
using Equip_t = void (*)(uint8_t* model, void* item, void* scene);
Member_t g_member = nullptr;
EquipItem_t g_equipItem = nullptr;
GetPtr_t g_sceneOwner = nullptr;  // [resultado+0x50] = escena
Equip_t g_equip = nullptr;
constexpr size_t kModelWeapons = 0x688;  // vector de modelos de armas

size_t WeaponCount(uint8_t* model) {
  return (Rd<uintptr_t>(model, kModelWeapons + 8) - Rd<uintptr_t>(model, kModelWeapons)) / 8;
}

// En el hilo principal y con el mapa ya corriendo (crea un modelo). again = el
// juego acaba de volver a armar a la jugadora.
void EquipTwin(bool again = false) {
  if (!g_equip || !g_twin || g_twinId != 0 || g_inSwap || g_afterBattle || !InList(g_mgr, g_twin)) return;
  uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel);
  if (!model) return;
  if (!again && model == g_equipTried) return;
  g_equipTried = model;
  const size_t had = WeaponCount(model);
  if (had > 0 && !again) return;
  uint8_t* member = g_member(g_twinId);
  void* item = member ? g_equipItem(member, 0) : nullptr;
  uint8_t* owner = g_sceneOwner();
  if (item && owner) g_equip(model, item, Rd<void*>(owner, 0x50));
  LOG("TwinFollow: bastón de Lydie %s%s (armas antes %zu, ahora %zu)",
      WeaponCount(model) > 0 ? "puesto" : "no se pudo poner", again ? " otra vez, junto con el de la jugadora" : "",
      had, WeaponCount(model));
}

// Las dos del juego que vuelven a armar a la jugadora (ver arriba).
void (*g_origFieldWeapon)(uint8_t* player) = nullptr;
void HkFieldWeapon(uint8_t* player) {
  g_origFieldWeapon(player);
  if (!g_inSwap) EquipTwin(true);  // en el cambio de gemela la crea DoSwap
}
void (*g_origResume)(uint8_t* field) = nullptr;
void HkResume(uint8_t* field) {
  g_origResume(field);
  if (g_twin && !g_afterBattle) {
    g_afterBattle = true;
    LOG("TwinFollow: volviste de una pelea; la gemela pega sin bastón hasta que se vuelva a crear");
  }
}

void StartStep(AtkStep st) {
  static const char* const kWand[] = {"wandAttack_start", "wandAttack_joint", "wandAttack_loop", "wandAttack_end",
                                      "wandAttack_loopend", "wandAttack_finish"};
  static const char* const kKick[] = {"kickAttack_start", "kickAttack_joint", "kickAttack_loop", "kickAttack_end",
                                      "kickAttack_loopend", "kickAttack_finish"};
  g_step = st;
  g_wantScript = (g_twinId == 0 ? kWand : kKick)[static_cast<int>(st)];
  g_wantMs = g_api->NowMs();
  g_stepTime = 0;
  g_stepHit = false;
  g_wantHit = false;
}

// Segundo del paso en que pega (los mismos tiempos que usa el juego), o -1.
float HitTime() {
  const bool lydie = g_twinId == 0;
  if (g_step == AtkStep::Start) return lydie ? 0.75f : 1.083f;
  if (g_step == AtkStep::Loop) return lydie ? 0.85f : 0.133f;
  return -1;
}

// Deja de ayudar: vuelve a seguirte por donde caminaste mientras tanto.
void EndHelp() {
  if (g_twin && Rd<uint8_t*>(g_twin, kChrModel)) {
    // Los scripts cambian la animación sin avisarle al personaje: hay que forzarla.
    g_setMotion(g_twin, kMotionIdle, -1, 0.2f, true, true);
    SetAnimSpeed(1.0f);
  }
  g_motion = kMotionIdle;
  g_speed = 0;
  g_idleTime = 0;
  g_landTime = 1;
  g_groundPt = g_twinPos;
  g_playerFidget = g_fidgetPending = false;
  ResetHelp();
}

// Dónde se para: a la misma distancia del objeto que tú, a un lado tuyo. De los
// dos lados, el que quede más cerca de por donde ya caminaste (ahí hay piso).
V3 HelpSpot(V3 q) {
  const V3 c{Rd<float>(g_helpObj, kGimPos), q.y, Rd<float>(g_helpObj, kGimPos + 8)};
  const float r = std::max(DistXZ(c, q), 70.0f);
  const float turn = std::clamp(2 * std::asin(std::min(1.0f, 65.0f / r)), 0.5f, 2.2f);
  const float base = YawOf(q - c);
  V3 best;
  float bestScore = 1e9f;
  for (const float side : {1.0f, -1.0f}) {
    const float a = base + side * turn;
    const V3 p{c.x + std::sin(a) * r, q.y, c.z + std::cos(a) * r};
    float walked = 400;
    for (const V3& h : g_history) walked = std::min(walked, DistXZ(p, h));
    const float score = walked + 0.3f * DistXZ(p, g_twinPos);
    if (score < bestScore) {
      bestScore = score;
      best = p;
    }
  }
  return best;
}

void TurnTo(float want, float rate, float dt) {
  g_yaw = WrapAngle(g_yaw + std::clamp(WrapAngle(want - g_yaw), -rate * dt, rate * dt));
  SetYaw(g_twin, g_yaw);
}

// Cada cuadro, antes de Drive. Regresa true si la gemela está ocupada ayudando.
bool UpdateHelp(uint8_t* player, float dt) {
  if (!g_helpReady) return false;
  if (g_help != Help::None && g_helpTwin != g_twin) ResetHelp();
  const V3 q = GetPos(player);
  const int hp = HelpHp();
  const int attack = PlayerAttack(player);
  const double now = g_api->NowMs();
  bool hitting = hp > 0 && (attack == kAtkStart || attack == kAtkJoint || attack == kAtkLoop) &&
                 g_helpEnabled.load() && Moving(g_state) && now - g_lastHitMs < 5000;
  // Tu ciclo nunca rompe el objeto: lo deja en 1 y el remate (la pose final) es
  // el que lo rompe. Con 1 de vida, ella remata al mismo tiempo que tú; con más,
  // sigue pegando a ver si tu remate lo rompe.
  bool closing = g_broke;
  if (g_help == Help::Attack && attack == kAtkFinish && hp > 0 && now - g_lastHitMs < 5000) {
    if (hp == 1) closing = true;
    else hitting = true;
  }
  // Cambiaste a otro objeto que a ella ya no le queda cerca.
  if ((hitting || closing) && !g_broke && g_help == Help::Attack &&
      DistXZ(g_twinPos, {Rd<float>(g_helpObj, kGimPos), 0, Rd<float>(g_helpObj, kGimPos + 8)}) > 450)
    hitting = closing = false;

  if (g_help == Help::None) {
    // Arranca desde tu primer golpe: casi todos se rompen en unos 3 segundos.
    if (!hitting || hp <= 1 || g_helpObj == nullptr || g_scriptsFail || g_placePending) return false;
    if (g_lastAir || g_drop || g_hop || !Rd<uint8_t*>(g_twin, kChrModel)) return false;
    if (DistXZ(g_twinPos, q) > 600 || std::fabs(g_twinPos.y - q.y) > 120 || Quarrel()) return false;
    g_help = Help::Walk;
    g_helpTwin = g_twin;
    g_helpSpot = HelpSpot(q);
    g_spotObj = g_helpObj;
    g_helpTime = 0;
    g_twinHits = 0;
    g_trail.clear();
    g_playerAir = false;
  }

  // Tú te puedes ir en lo que ella termina: que quede tu rastro.
  g_lastPlayer = q;
  g_havePlayer = true;
  RecordStep(player, q);

  if (g_help == Help::Walk) {
    g_helpTime += dt;
    if (!hitting || g_helpTime > 3) {
      EndHelp();
      return true;
    }
    if (g_spotObj != g_helpObj) {
      g_helpSpot = HelpSpot(q);
      g_spotObj = g_helpObj;
    }
    const float d = DistXZ(g_twinPos, g_helpSpot);
    if (d > 4) {
      const float runAt = RunThreshold(player);
      const float target = std::min(runAt * 1.2f, 150 + d * 8);
      g_speed += std::clamp(target - g_speed, -4000 * dt, 2500 * dt);
      const float step = std::min(d, g_speed * dt);
      const V3 to = g_helpSpot - g_twinPos;
      g_twinPos = g_twinPos + to * (step / d);
      g_setPos(g_twin, &g_twinPos.x);
      TurnTo(YawOf(to), 12, dt);
      const float v = g_speed;
      if (v >= runAt || (g_motion == kMotionRun && v >= runAt * 0.85f)) {
        SetMotion(kMotionRun);
        SetAnimSpeed(std::clamp(v * 0.01f * 0.14f, 1.0f, 1.8f));
      } else {
        SetMotion(kMotionWalk);
        SetAnimSpeed(std::clamp(v * 0.01f * 0.58f, 0.6f, 1.8f));
      }
      return true;
    }
    g_speed = 0;
    SetMotion(kMotionIdle);
    SetAnimSpeed(1.0f);
  }

  const bool exists = GimmickExists(g_helpObj);
  float face = g_yaw;
  if (exists) face = YawOf(V3{Rd<float>(g_helpObj, kGimPos), 0, Rd<float>(g_helpObj, kGimPos + 8)} - g_twinPos);
  if (g_help == Help::Walk) {
    TurnTo(face, 12, dt);
    if (std::fabs(WrapAngle(face - g_yaw)) < 0.6f) {  // lo que falte lo gira al empezar
      g_help = Help::Attack;
      StartStep(AtkStep::Start);
    }
    return true;
  }

  // Atacando.
  if (hitting) TurnTo(face, 12, dt);
  if (g_wantScript) {  // pedido; lo corre HkUserMode en el siguiente cuadro
    if (now - g_wantMs > 3000) {
      LOG("TwinFollow: el juego no corrió %s; deja de ayudar", g_wantScript);
      EndHelp();
    }
    return true;
  }
  g_stepTime += dt;
  const float hitAt = HitTime();
  if (!g_stepHit && hitAt >= 0 && g_stepTime >= hitAt) {
    g_stepHit = true;
    g_wantHit = hp > 1;
  }
  if (g_stepTime < 0.1f || (!TwinScriptDone() && g_stepTime < 6)) return true;
  if (g_step == AtkStep::Start && g_stepTime < 0.3f) {
    g_scriptsFail = true;  // no repetir algo que no se ve
    LOG("TwinFollow: el ataque de la gemela %d terminó luego luego (%.2f s); ya no ayudará", g_twinId, g_stepTime);
    EndHelp();
    return true;
  }
  // Si lo rompen juntas, remata con la misma pose que tu personaje. Desde el
  // primer golpe pasa antes por el enlace, que es de donde sale la pose.
  switch (g_step) {
    case AtkStep::Start: StartStep(hitting || closing ? AtkStep::Joint : AtkStep::End); break;
    case AtkStep::Joint:
    case AtkStep::Loop:
      StartStep(closing ? AtkStep::Finish : hitting ? AtkStep::Loop : AtkStep::LoopEnd);
      break;
    default:
      LOG("TwinFollow: la gemela %d ayudó con %d golpes%s", g_twinId, g_twinHits,
          g_step == AtkStep::Finish ? " y remató con la pose" : "");
      EndHelp();
  }
  return true;
}

// Cerebro del jugador: aquí corre el juego los pasos de su ataque.
uint64_t HkUserMode(void* self, uint8_t* brain, float dt, float yaw) {
  const uint64_t r = g_origUserMode(self, brain, dt, yaw);
  if (g_wantScript && g_help == Help::Attack && g_twin && g_twin == g_helpTwin && g_api->NowMs() - g_wantMs < 3000) {
    if (uint8_t* model = Rd<uint8_t*>(g_twin, kChrModel)) {
      RunScript(g_wantScript, Rd<int>(model, kModelId));
      g_wantScript = nullptr;
      g_stepTime = 0;
    }
  }
  return r;
}

void TwinHit() {
  const int hp = HelpHp();
  if (hp <= 1 || hp >= Rd<int>(g_helpObj, kGimMaxHp)) return;
  const int last = Rd<int>(g_helpObj, kGimLastDmg);
  const bool perHit = Rd<int>(g_helpObj, kGimType) == kGimPerHit;
  // El efecto del golpe sale en el modelo del objeto.
  if (uint8_t* body = Rd<uint8_t*>(g_helpObj, kGimBody)) {
    uint8_t* chr = Rd<uint8_t* (*)(uint8_t*)>(Rd<uint8_t*>(body, 0), kVtGimBodyChr)(body);
    uint8_t* model = chr ? Rd<uint8_t*>(chr, kChrModel) : nullptr;
    if (model) RunScript(g_twinId == 0 ? "wandRepeatHitEffect" : "kickRepeatHitEffect", Rd<int>(model, kModelId));
  }
  g_ownDamage = true;
  auto damage = Rd<Damage_t>(Rd<uint8_t*>(g_helpObj, 0), 0x1E0);
  damage(g_helpObj, 1);
  g_ownDamage = false;
  std::memcpy(g_helpObj + kGimLastDmg, &last, 4);
  ++g_twinHits;
  if (!perHit) return;
  for (auto& o : g_owed)
    if (o.first == g_helpObj) {
      ++o.second;
      return;
    }
  g_owed.emplace_back(g_helpObj, 1);
}

// ¿El ataque del jugador está pegando en este cuadro? La llaman de varios lados y
// alguno puede ir en otro hilo: solo cuenta la revisión de los objetos del campo
// (la que busca con cuál estás), que corre cada cuadro en el estado normal.
const void* g_hitWindowRet = nullptr;
bool HkHitWindow(uint8_t* player) {
  if (_ReturnAddress() == g_hitWindowRet) {
    EquipTwin();
    if (g_wantHit) {
      g_wantHit = false;
      if (g_help == Help::Attack) TwinHit();
    }
  }
  return g_origHitWindow(player);
}

// Golpe del jugador: de aquí sale a qué objeto ayudar.
void HkDamage(uint8_t* obj, int n) {
  if (g_ownDamage) {
    g_origDamage(obj, n);
    return;
  }
  const int type = Rd<int>(obj, kGimType);
  g_origDamage(obj, n);
  if (type != kGimPerHit && type != kGimAtEnd) return;
  g_broke = obj == g_helpObj && g_help == Help::Attack && Rd<int>(obj, kGimHp) <= 0;
  const double now = g_api->NowMs();
  if (obj != g_helpObj && g_help != Help::None) g_wantHit = false;
  g_hits = obj == g_helpObj && now - g_lastHitMs < 5000 ? g_hits + 1 : 1;
  if (g_hits == 1) LOG("TwinFollow: golpeas un objeto con barra (tipo 0x%X, vida %d de %d)", type, Rd<int>(obj, kGimHp), Rd<int>(obj, kGimMaxHp));
  g_helpObj = obj;
  g_lastHitMs = now;
  for (auto it = g_owed.begin(); it != g_owed.end(); ++it) {
    if (it->first != obj) continue;
    const int dmg = Rd<int>(obj, kGimLastDmg) + it->second;  // cuántas cosas da este golpe
    std::memcpy(obj + kGimLastDmg, &dmg, 4);
    g_owed.erase(it);
    break;
  }
}

// Antes del NpcMgr::Update original: crear o quitar (la lista no se recorre).
void SyncMgr(uint8_t* mgr) {
  if (mgr != g_mgr) {  // otro mapa / otro administrador: lo nuestro ya no existe
    g_mgr = mgr;
    g_twin = nullptr;
    g_bubble = {};
    g_history.clear();
    g_havePlayer = false;
    g_otherTwinLogged = false;
    g_placePending = g_loadSpawn = g_fishing = g_twinGone = false;
    ResetHelp();
    g_helpObj = nullptr;
    g_owed.clear();
  }
  if (g_twinGone || (g_twin && !InList(mgr, g_twin))) {
    LOG("TwinFollow: la gemela ya no está en la lista (la quitó el juego)");
    g_twin = nullptr;
    g_twinGone = false;
    // Casi siempre es un evento que va empezando (borra a todos antes de que el
    // estado cambie): no volver a crearla luego luego.
    g_normalTime = -kGoneDelay;
    g_bubble = {};
    g_placePending = g_loadSpawn = false;
    ResetHelp();
  }
}

int OtherTwin(uint8_t* player) {
  const int leader = Rd<int>(player, kChrId);
  return leader == 0 ? 1 : leader == 1 ? 0 : -1;
}

// El juego crea los NPCs del mapa nuevo durante la carga (CreateMapNpcs).
// Crearla ahí mismo hace que su modelo cargue con el mapa, como los demás, y
// ya esté cuando se quita la pantalla de carga.
void HkMapNpcs(uint8_t* mgr, int fieldType, int mode) {
  if (g_inSwap) return;  // el cambio de gemela no borró a nadie: no hay nada que recrear
  g_origMapNpcs(mgr, fieldType, mode);
  if (!mgr || !g_enabled.load()) return;
  SyncMgr(mgr);
  if (g_twin) return;
  const FieldState st = CurrentState();
  if (st == FieldState::Event || st == FieldState::Fishing) return;
  uint8_t* player = Rd<uint8_t*>(mgr, kMgrPlayer);
  if (!player) return;
  const int other = OtherTwin(player);
  if (other < 0 || OtherWithId(mgr, other)) return;
  Spawn(mgr, player, other);
  if (g_twin) {
    g_placePending = true;
    g_loadSpawn = true;
    LOG("TwinFollow: creada junto con los NPCs del mapa (durante la carga)");
  }
}

// Comandos de evento que ponen a un personaje en el campo. El juego primero busca
// si ya hay uno con ese id y, si lo hay, lo usa: agarraría la nuestra, y al
// quitarla después se llevaría lo que el evento le pegó (ZZ01_190 le pega las
// pistolas a Suelle y tronaba). Se quita la nuestra antes y el juego crea la
// suya; mientras esté, la nuestra no vuelve (OtherWithId).
using CharaCmd_t = bool (*)(void* self, int** args);  // args = vector<int>: comando, personaje...
CharaCmd_t g_origCharaCmd = nullptr;
uint8_t* (*g_fieldMap)() = nullptr;
constexpr int kCmdAdd = 0x71000003, kCmdAddEx = 0x71000004, kCmdAddEx2 = 0x71000028;

bool HkCharaCmd(void* self, int** args) {
  if (g_twin && args[1] - args[0] >= 2) {
    const int cmd = args[0][0];
    if ((cmd == kCmdAdd || cmd == kCmdAddEx || cmd == kCmdAddEx2) && args[0][1] == g_twinId) {
      uint8_t* map = g_fieldMap();
      if (map && Rd<uint8_t*>(map, 0x10) == g_mgr && InList(g_mgr, g_twin)) {
        RemoveTwin("un evento pone a su propia gemela");
        g_placePending = g_loadSpawn = false;
      }
    }
  }
  return g_origCharaCmd(self, args);
}

void Pre(uint8_t* mgr, float dt) {
  SyncMgr(mgr);
  uint8_t* player = Rd<uint8_t*>(mgr, kMgrPlayer);
  if (!player) {
    g_havePlayer = false;
    return;
  }

  // Historial de pasos del jugador (para ponerla detrás al aparecer). Un salto
  // grande es otro mapa o un teletransporte: lo de antes ya no sirve.
  const V3 q = GetPos(player);
  if (!g_history.empty() &&
      (DistXZ(q, g_history.back()) > 600 || std::fabs(q.y - g_history.back().y) > 600))
    g_history.clear();
  if (!PlayerInAir(player) && (g_history.empty() || DistXZ(q, g_history.back()) >= 15)) {
    g_history.push_back(q);
    if (g_history.size() > 64) g_history.pop_front();
  }

  const FieldState st = CurrentState();
  g_normalTime = st == FieldState::Normal ? g_normalTime + dt : 0;
  if (st == FieldState::Normal) g_loadSpawn = g_fishing = false;
  if (st == FieldState::Fishing) g_fishing = true;
  if (st != g_state) {
    if (st == FieldState::Event) {
      g_eventTime = 0;
      g_eventPlayer = q;
    }
    g_state = st;
    // Si está atacando, primero termina su animación (UpdateHelp).
    if (!Moving(st) && g_twin && !(g_help == Help::Attack && g_helpTwin == g_twin)) {
      ResetHelp();
      ResetMotionState();
      SetMotion(kMotionIdle);
      SetAnimSpeed(1.0f);
    }
  }

  const int other = OtherTwin(player);
  if (g_twin && g_twinId != other) RemoveTwin("cambiaste de gemela");
  if (!g_enabled.load()) {
    if (g_twin) RemoveTwin("opción apagada");
    return;
  }
  if (other < 0) return;
  if (st == FieldState::Event && g_twin && g_loadSpawn) {
    // El mapa empieza con un evento: todavía nadie la vio, se va ya.
    RemoveTwin("el mapa empieza con un evento");
    g_placePending = g_loadSpawn = false;
    return;
  }
  if (st == FieldState::Event && !g_fishing) {
    // No de golpe: casi todos los eventos empiezan oscureciendo la pantalla.
    // Se queda quieta un momento y se va ya con la pantalla negra, o en cuanto
    // el evento mueve al jugador (ya está armando la escena).
    if (g_twin) {
      g_eventTime += dt;
      if (g_eventTime >= kEventHold || DistXZ(q, g_eventPlayer) > 100 || std::fabs(q.y - g_eventPlayer.y) > 100)
        RemoveTwin("empieza un evento");
    }
    return;
  }
  if (OtherWithId(mgr, other)) {  // el mapa ya trae a la otra gemela
    if (g_twin) RemoveTwin("el mapa ya tiene a la otra gemela");
    if (!g_otherTwinLogged) LOG("TwinFollow: este mapa ya tiene a la gemela %d; no se crea otra", other);
    g_otherTwinLogged = true;
    return;
  }
  // Unos cuadros en estado normal (los NPCs del mapa ya están puestos para
  // entonces): así aparece casi junto contigo al llegar.
  if (!g_twin && st == FieldState::Normal && g_normalTime >= kSpawnDelay) Spawn(mgr, player, other);
}

// Error del juego: un NPC que se crea con la cámara encima nace apagado, y al
// alejarse la cámara pasa a "a la vista" sin que nadie lo prenda (al jugador sí
// lo prende). Apagado no se actualiza, así que se queda invisible para siempre.
// Pasa al cambiar de gemela con la cámara pegada a la que dejas.
void FixHidden() {
  if (Rd<int>(g_twin, kChrHideState) != 1 || Rd<uint8_t>(g_twin, kChrShown) != 0) return;
  g_twin[kChrShown] = 1;
  LOG("TwinFollow: la gemela %d se había quedado invisible por crearse junto a la cámara; ya se ve", g_twinId);
}

void Post(uint8_t* mgr, float dt) {
  if (!g_twin || mgr != g_mgr) return;
  FixHidden();
  UpdateBubble();
  if (g_coldFace && Rd<uint8_t*>(g_twin, kChrModel)) g_coldFace(g_twin);
  if (g_help != Help::None) {
    uint8_t* player = Rd<uint8_t*>(mgr, kMgrPlayer);
    if (player && UpdateHelp(player, dt)) return;
  }
  if (!Moving(g_state)) {
    // Pescando: se queda a tu lado y te voltea a ver (o te da la espalda).
    uint8_t* player = Rd<uint8_t*>(mgr, kMgrPlayer);
    if (g_fishing && player && Rd<uint8_t*>(g_twin, kChrModel)) {
      const V3 d = GetPos(player) - GetPos(g_twin);
      if (std::hypot(d.x, d.z) > 1) {
        const float diff = WrapAngle(StandYaw(d) - g_yaw);
        g_yaw = WrapAngle(g_yaw + std::clamp(diff, -3 * dt, 3 * dt));
        SetYaw(g_twin, g_yaw);
      }
    }
    return;
  }
  uint8_t* player = Rd<uint8_t*>(mgr, kMgrPlayer);
  if (!player) return;
  if (g_help == Help::None && UpdateHelp(player, dt)) return;
  Drive(player, dt);
}

bool g_dtLogged = false;

uint8_t HkNpcUpdate(uint8_t* mgr, uint8_t* ctx) {
  float dt = ctx ? Rd<float>(ctx, 0x1C) : 0;
  if (!g_dtLogged) {
    g_dtLogged = true;
    LOG("TwinFollow: primer NpcMgr::Update (mgr %p, dt %.5f)", mgr, dt);
  }
  if (!(dt > 0)) dt = 0;
  dt = std::min(dt, 0.1f);
  if (mgr) Pre(mgr, dt);
  const uint8_t r = g_origUpdate(mgr, ctx);
  if (mgr && dt > 0) Post(mgr, dt);
  return r;
}

// ---------------------------------------------------------------------------
// Cambio de gemela en el campo
//
// El taller cambia de gemela con una función que no recarga nada (lo que se
// ve como recarga es la pantalla negra que pone alrededor): borra los NPCs,
// cambia la variable 4 (líder), recrea al jugador en su lugar, avisa a la
// cámara y a la interfaz, dice la frase del cambio y recrea los NPCs del mapa.
// Aquí se llama igual, pero sin borrar ni recrear los NPCs del mapa (en el
// campo la otra gemela es nuestra), y después se intercambian los lugares:
// la nueva jugadora queda donde estaba la gemela y la anterior se queda donde
// estabas tú. La cámara se desliza de un lugar al otro.
//
// El aviso va en la barra de botones de abajo, junto a "Menu": el juego lo
// pone con la misma función con la que registra cada botón (texto + ¿se
// presionó?), así que sale y se oculta con el resto, en la tecla del juego.
// ---------------------------------------------------------------------------

using CreateNpc_t = uint8_t* (*)(uint8_t* mgr, int id, int state, int extra, int mode, void* data, const float* pos,
                                 bool flag);
using SwapFn_t = void (*)(void* self);
using ClearNpcs_t = void (*)(uint8_t* mgr);
using HelpButton_t = bool (*)(int slot, int mode, int text, bool flag);
using MoveUpd_t = uint8_t (*)(uint8_t* move, float dt);

std::atomic<bool> g_swapEnabled{true};
CreateNpc_t g_createNpc = nullptr;  // sin el "¿ya está o es la líder?" de AddNpcIfMissing
SwapFn_t g_swapFn = nullptr;        // la del taller; no usa su argumento
ClearNpcs_t g_origClearNpcs = nullptr;
HelpButton_t g_origHelp = nullptr;
GetPtr_t g_camMgr = nullptr;  // [[resultado]+g_camCtlOff] = CameraCFieldMap
int32_t g_camCtlOff = 0;
MoveUpd_t g_origMoveUpd = nullptr;
double g_lastSwapMs = -1e9;

// Botones (ranuras de la tabla de teclas del juego) y textos de la barra.
constexpr int kSlotMenu = 3;              // TAB / triángulo
constexpr int kSlotSwap = 4;              // Q / L1: el campo no la usa
constexpr int kTextMenu = 0x40002D;       // "Menu" del estado normal del campo
constexpr int kTextChangeChara = 0x400003;  // "Change Character"

// Cámara: CameraCFieldMap+0x380 es un UtilMove<Vector3> con el punto que sigue
// (+0x28 = valor actual; el juego lo pone en tu posición cada cuadro).
constexpr size_t kCamFollowMove = 0x380, kMoveCur = 0x28;
constexpr float kCamGlide = 0.55f;  // segundos
uint8_t* g_camMove = nullptr;
V3 g_camFrom, g_camLastVal, g_camLastAdd;
bool g_camActive = false, g_camHasAdd = false;
double g_camStart = 0;

// Música: la ciudad y el taller tienen un arreglo para cada gemela (fm_capital01_l
// y _s, fm_atelier01_l y _s). El campo recalcula la canción cada cuadro según la
// líder y, si cambia, pone la otra con PlayBgmFade(id, segundos, ...), con solo
// medio segundo de transición. Justo después del cambio de gemela se alarga.
using PlayBgmFade_t = void (*)(int id, float fade, int flags);
PlayBgmFade_t g_origPlayBgm = nullptr;
constexpr float kSwapMusicFade = 2.5f;  // segundos
constexpr double kSwapMusicWindowMs = 3000;

void HkPlayBgm(int id, float fade, int flags) {
  if (g_api->NowMs() - g_lastSwapMs < kSwapMusicWindowMs && fade < kSwapMusicFade) fade = kSwapMusicFade;
  g_origPlayBgm(id, fade, flags);
}

// La frase del cambio ("Let's go!"): el taller la pide al final, después de recrear
// a la jugadora. La voz se lee del disco en segundo plano y suena cuando llega, y
// para entonces ya está pedido el modelo de la nueva jugadora, así que salía como
// un segundo tarde. Aquí se pide justo antes de recrearla (la líder ya cambió, así
// que es la frase correcta) y la del final se salta.
using VoiceId_t = int (*)(int kind);
using PlayVoice_t = int (*)(int id, int channel);
using RecreatePlayer_t = void (*)(void* self, int id);
constexpr int kVoiceSwap = 0xF;
VoiceId_t g_voiceId = nullptr;
PlayVoice_t g_origPlayVoice = nullptr;
RecreatePlayer_t g_origRecreate = nullptr;
bool g_swapVoiceDone = false;

// Si la frase anterior todavía suena, PlayVoice la apaga con StopVoice(mgr, canal,
// 100 ms), que se queda en un ciclo de Sleep(1) hasta que se calla: el cuadro se
// iba a unos 125 ms al cambiar dos veces seguidas. En el cambio de gemela se apaga
// en 10 ms (lo justo para que no truene el audio).
using StopVoice_t = void (*)(void* mgr, int channel, int fadeMs);
StopVoice_t g_origStopVoice = nullptr;
constexpr int kSwapVoiceFadeMs = 10;

void HkStopVoice(void* mgr, int channel, int fadeMs) {
  if (g_inSwap) fadeMs = std::min(fadeMs, kSwapVoiceFadeMs);
  g_origStopVoice(mgr, channel, fadeMs);
}

void HkRecreatePlayer(void* self, int id) {
  if (g_inSwap && !g_swapVoiceDone && g_voiceId) {
    g_origPlayVoice(g_voiceId(kVoiceSwap), 0);
    g_swapVoiceDone = true;
  }
  g_origRecreate(self, id);
}

int HkPlayVoice(int id, int channel) {
  if (g_inSwap && g_swapVoiceDone) return id;  // ya sonó antes de recrear a la jugadora
  return g_origPlayVoice(id, channel);
}

void HkClearNpcs(uint8_t* mgr) {
  if (g_inSwap) return;
  g_origClearNpcs(mgr);
}

// Mientras dura, la cámara mira a un punto que va del lugar de antes al de
// ahora (con arranque y frenado suaves) en vez de brincar.
uint8_t HkMoveUpd(uint8_t* move, float dt) {
  if (move != g_camMove || !g_camActive) return g_origMoveUpd(move, dt);
  float* cur = reinterpret_cast<float*>(move + kMoveCur);
  // Si nadie lo reescribió desde el cuadro anterior, se quita lo que se sumó.
  if (g_camHasAdd && std::memcmp(cur, &g_camLastVal, sizeof(V3)) == 0) {
    cur[0] -= g_camLastAdd.x;
    cur[1] -= g_camLastAdd.y;
    cur[2] -= g_camLastAdd.z;
  }
  g_camHasAdd = false;
  const uint8_t r = g_origMoveUpd(move, dt);
  const double t = (g_api->NowMs() - g_camStart) / (kCamGlide * 1000.0);
  if (t >= 1) {
    g_camActive = false;
    return r;
  }
  const float s = static_cast<float>(t * t * (3 - 2 * t));
  const V3 game{cur[0], cur[1], cur[2]};
  const V3 add = (g_camFrom - game) * (1 - s);
  cur[0] += add.x;
  cur[1] += add.y;
  cur[2] += add.z;
  g_camLastAdd = add;
  std::memcpy(&g_camLastVal, cur, sizeof(V3));
  g_camHasAdd = true;
  return r;
}

uint8_t* CameraFollowMove() {
  if (!g_camMgr || !g_origMoveUpd) return nullptr;
  uint8_t* cm = g_camMgr();
  uint8_t* cam = cm ? Rd<uint8_t*>(cm, 0) : nullptr;
  uint8_t* ctl = cam ? Rd<uint8_t*>(cam, g_camCtlOff) : nullptr;
  const char* name = ctl ? ClassName(ctl) : nullptr;
  if (!name || std::strcmp(name, ".?AVCameraCFieldMap@@") != 0) return nullptr;
  return ctl + kCamFollowMove;
}

bool SwapReady(uint8_t** playerOut) {
  if (!g_swapFn || !g_swapEnabled.load() || !g_enabled.load() || g_inSwap) return false;
  if (!g_twin || !g_mgr || g_state != FieldState::Normal || g_placePending || g_loadSpawn) return false;
  if (!InList(g_mgr, g_twin) || !Rd<uint8_t*>(g_twin, kChrModel)) return false;
  uint8_t* player = Rd<uint8_t*>(g_mgr, kMgrPlayer);
  if (!player || OtherTwin(player) != g_twinId || PlayerInAir(player)) return false;
  if (g_lastAir || g_drop || g_hop) return false;  // a medio salto
  if (g_help != Help::None) return false;  // pegándole a algo
  const V3 p = GetPos(player), t = GetPos(g_twin);
  if (DistXZ(p, t) > 1200 || std::fabs(p.y - t.y) > 300) return false;
  if (g_api->NowMs() - g_lastSwapMs < 600) return false;
  *playerOut = player;
  return true;
}

void DoSwap(uint8_t* player) {
  uint8_t* mgr = g_mgr;
  uint8_t* oldTwin = g_twin;
  const int oldLeader = Rd<int>(player, kChrId), newLeader = g_twinId;
  const V3 p0 = GetPos(player), t = GetPos(oldTwin);
  const float yaw0 = GetYaw(player), yawT = g_yaw;

  uint8_t* camMove = CameraFollowMove();
  V3 camFrom = p0;
  if (camMove) std::memcpy(&camFrom, camMove + kMoveCur, sizeof(V3));

  // En el mismo orden que el taller: nunca dos personajes iguales a la vez
  // (al destruir uno, el otro se queda invisible y luego truena). Primero se
  // va la gemela, luego el juego cambia de jugadora y al final la que dejas
  // vuelve como NPC donde estabas.
  RemoveTwin("pasa a ser la jugadora");
  g_inSwap = true;
  g_swapVoiceDone = false;
  g_swapFn(nullptr);
  g_inSwap = false;
  g_lastSwapMs = g_api->NowMs();

  uint8_t* np = Rd<uint8_t*>(mgr, kMgrPlayer);
  if (!np || Rd<int>(np, kChrId) != newLeader) {
    LOG("TwinFollow: cambio de gemela: el juego no cambió de jugadora (%p, id %d)", np, np ? Rd<int>(np, kChrId) : -1);
    return;  // Pre la vuelve a crear
  }
  // La nueva jugadora, donde estaba la gemela y viendo hacia donde ella veía.
  g_setPos(np, &t.x);
  SetYaw(np, yawT);

  uint8_t* hold = g_createNpc(mgr, oldLeader, g_npcState ? g_npcState() : -1, 0, 0, nullptr, &p0.x, true);
  if (!hold) {
    LOG("TwinFollow: cambio de gemela: no se pudo crear a la gemela %d", oldLeader);
    return;
  }
  if (g_setColl) g_setColl(hold, false);
  SetYaw(hold, yaw0);

  g_twin = hold;
  g_twinId = oldLeader;
  g_equipTried = nullptr;
  g_afterBattle = false;
  g_bubble = {};
  ResetMotionState();
  g_twinPos = p0;
  g_groundPt = p0;
  g_yaw = yaw0;
  g_history.clear();
  g_history.push_back(p0);
  g_history.push_back(t);
  g_lastPlayer = t;
  g_havePlayer = true;
  g_playerSpeed = 0;
  g_playerAir = false;
  g_playerFidget = g_fidgetPending = false;

  if (camMove && DistXZ(camFrom, t) > 1) {
    g_camMove = camMove;
    g_camFrom = camFrom;
    g_camHasAdd = false;
    g_camStart = g_api->NowMs();
    g_camActive = true;
  }
  LOG("TwinFollow: cambio de gemela en el campo: %d -> %d (jugadora en %.0f %.0f %.0f, gemela en %.0f %.0f %.0f%s)",
      oldLeader, newLeader, t.x, t.y, t.z, p0.x, p0.y, p0.z, camMove ? "" : ", cámara sin deslizar");
}

// La función con la que el juego registra un botón en la barra de abajo y
// pregunta si se presionó. Cuando el estado normal del campo pone "Menu"
// (estás parada y puedes abrirlo), se agrega "Change Character".
bool HkHelp(int slot, int mode, int text, bool flag) {
  const bool r = g_origHelp(slot, mode, text, flag);
  if (slot != kSlotMenu || text != kTextMenu) return r;
  uint8_t* player = nullptr;
  if (!SwapReady(&player)) return r;
  if (g_origHelp(kSlotSwap, 1, kTextChangeChara, true) && !r) DoSwap(player);
  return r;
}

// ---------------------------------------------------------------------------
// Opciones e inicio
// ---------------------------------------------------------------------------

void OnEnabled(int32_t v, void*) { g_enabled = v != 0; }
void OnDistance(int32_t v, void*) { g_distance = std::clamp(v, 80, 400); }

bool InLoader(const BarrelAPI* api, const void* fn) {
  HMODULE fnMod = nullptr, logMod = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  if (!fn || !GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(fn), &fnMod)) return false;
  if (!GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(api->Log), &logMod)) return false;
  return fnMod == logMod;
}

void OnSwap(int32_t v, void*) { g_swapEnabled = v != 0; }
void OnHelp(int32_t v, void*) { g_helpEnabled = v != 0; }

bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) LOG("TwinFollow: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
  return st == MH_OK;
}

// Cambio de gemela en el campo: la función del taller, lo que borra y recrea
// los NPCs (para saltárselo), el registro de botones de la barra y la cámara.
void HookSwap(uint8_t* createNpc) {
  // La del taller: ClearNpcs(GetNpcMgr()); jugador = GetPlayer(); SetFlag(0x3DB, ...).
  uint8_t* swap = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 50 E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? B9 DB 03 00 00 8B B8 98 00 "
      "00 00");
  // Registro de botón (ranura, modo, texto, ?): guarda el texto de la ranura y regresa si se presionó.
  // Sin sus primeros 5 bytes: el mapa completo de Modern Features engancha la misma función y carga antes.
  constexpr size_t kHelpHead = 5;
  uint8_t* help = aob::FindUnique(
      "48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 30 48 63 F1 4C 8D 3D ?? ?? ?? ?? 41 0F "
      "B6 E9 41 8B D8 44 8B F2 45 39 84 B7");
  if (help) {
    help -= kHelpHead;
    static const uint8_t kHelp[] = {0x48, 0x89, 0x5C, 0x24, 0x08};
    if (help[0] != 0xE9 && std::memcmp(help, kHelp, sizeof kHelp) != 0) help = nullptr;
  }
  uint8_t* clear = nullptr;
  if (swap && swap[0x12] == 0xE8) {
    clear = aob::Rel32(swap + 0x13);
    static const uint8_t kClear[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89,
                                     0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x59, 0x20};
    if (std::memcmp(clear, kClear, sizeof kClear) != 0) clear = nullptr;
  }
  if (!swap || !help || !clear || !createNpc || !g_origMapNpcs) {
    LOG("TwinFollow: no se encontró lo del cambio de gemela (taller=%p botones=%p ClearNpcs=%p CreateNpc=%p "
        "CreateMapNpcs=%s); sin cambio en el campo",
        swap, help, clear, createNpc, g_origMapNpcs ? "sí" : "no");
    return;
  }
  // Cámara: GetCameraMgr() y [[mgr]+off] (las dos llamadas que hace el taller para avisarle a la cámara).
  if (swap[0x103] == 0xE8 && swap[0x10B] == 0xE8) {
    uint8_t* get = aob::Rel32(swap + 0x104);
    uint8_t* sub = aob::Rel32(swap + 0x10C);
    static const uint8_t kSub[] = {0x48, 0x8B, 0x01, 0x48, 0x8B, 0x80};
    if (get[0] == 0x48 && get[1] == 0x8B && get[2] == 0x05 && get[7] == 0xC3 &&
        std::memcmp(sub, kSub, sizeof kSub) == 0 && sub[10] == 0xC3) {
      g_camMgr = reinterpret_cast<GetPtr_t>(get);
      std::memcpy(&g_camCtlOff, sub + 6, 4);
    }
  }
  // UtilMove<Vector3>::Update(move, dt): el que mueve el punto que sigue la cámara.
  uint8_t* moveUpd = aob::FindUnique(
      "40 53 48 83 EC 40 F3 0F 10 81 98 00 00 00 48 8B D9 0F 29 74 24 30 0F 28 F1 0F 57 C9 0F 2F C1 0F 86");
  if (!Hook(clear, reinterpret_cast<void*>(&HkClearNpcs), reinterpret_cast<void**>(&g_origClearNpcs), "ClearNpcs"))
    return;
  if (!Hook(help, reinterpret_cast<void*>(&HkHelp), reinterpret_cast<void**>(&g_origHelp), "el registro de botones"))
    return;
  g_createNpc = reinterpret_cast<CreateNpc_t>(createNpc);
  g_swapFn = reinterpret_cast<SwapFn_t>(swap);
  if (!g_camMgr || !moveUpd ||
      !Hook(moveUpd, reinterpret_cast<void*>(&HkMoveUpd), reinterpret_cast<void**>(&g_origMoveUpd), "la cámara"))
    LOG("TwinFollow: la cámara no se deslizará al cambiar de gemela");
  // PlayBgmFade(id, segundos, ?): con la que el campo cambia de canción.
  uint8_t* playBgm =
      aob::FindUnique("48 89 5C 24 08 57 48 83 EC 70 8B D9 0F 29 74 24 60 48 8D 0D ?? ?? ?? ?? 41 8B D0 41 8B F8 0F 28 F1 E8");
  if (!playBgm ||
      !Hook(playBgm, reinterpret_cast<void*>(&HkPlayBgm), reinterpret_cast<void**>(&g_origPlayBgm), "la música"))
    LOG("TwinFollow: la música cambiará como siempre al cambiar de gemela");
  // La frase del cambio: VoiceId(0xF) y PlayVoice(id, 0) al final del taller;
  // RecreatePlayer(self, id) justo después de cambiar la líder.
  {
    static const uint8_t kVoiceIdHead[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0xF9};
    static const uint8_t kPlayVoiceHead[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x8B, 0xD9, 0x8B, 0xFA};
    static const uint8_t kRecreateHead[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
    uint8_t *voiceId = nullptr, *playVoice = nullptr, *recreate = nullptr;
    if (swap[0x177] == 0xE8 && swap[0x180] == 0xE8 && swap[0xAF] == 0xE8 && swap[0x172] == 0xB9 && swap[0x173] == kVoiceSwap) {
      voiceId = aob::Rel32(swap + 0x178);
      playVoice = aob::Rel32(swap + 0x181);
      recreate = aob::Rel32(swap + 0xB0);
    }
    if (voiceId && std::memcmp(voiceId, kVoiceIdHead, sizeof kVoiceIdHead) == 0 && playVoice &&
        std::memcmp(playVoice, kPlayVoiceHead, sizeof kPlayVoiceHead) == 0 && recreate &&
        std::memcmp(recreate, kRecreateHead, sizeof kRecreateHead) == 0 &&
        Hook(playVoice, reinterpret_cast<void*>(&HkPlayVoice), reinterpret_cast<void**>(&g_origPlayVoice), "la voz")) {
      g_voiceId = reinterpret_cast<VoiceId_t>(voiceId);
      if (!Hook(recreate, reinterpret_cast<void*>(&HkRecreatePlayer), reinterpret_cast<void**>(&g_origRecreate),
                "la recreación de la jugadora"))
        g_voiceId = nullptr;
    }
    if (!g_voiceId) LOG("TwinFollow: la frase del cambio sonará cuando la ponga el juego");
  }
  uint8_t* stopVoice = aob::FindUnique(
      "48 89 5C 24 18 48 89 7C 24 20 41 56 48 83 EC 50 48 83 39 00 45 8B F0 48 63 FA 48 8B D9 0F 84");
  if (!stopVoice || !Hook(stopVoice, reinterpret_cast<void*>(&HkStopVoice),
                          reinterpret_cast<void**>(&g_origStopVoice), "el apagado de la voz"))
    LOG("TwinFollow: cambiar de gemela mientras suena una frase dará un tirón");
  LOG("TwinFollow: cambio de gemela en el campo listo (taller exe+0x%llX, botones exe+0x%llX)",
      static_cast<unsigned long long>(Rva(swap)), static_cast<unsigned long long>(Rva(help)));
}

// Todas las coincidencias de un patrón en el .text del exe.
std::vector<uint8_t*> FindAll(const char* pattern) {
  std::vector<uint8_t*> out;
  auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
    if (std::strncmp(reinterpret_cast<const char*>(sec->Name), ".text", 8) != 0) continue;
    uint8_t* from = base + sec->VirtualAddress;
    uint8_t* end = from + sec->Misc.VirtualSize;
    while (uint8_t* hit = aob::FindIn(from, static_cast<size_t>(end - from), pattern)) {
      out.push_back(hit);
      from = hit + 1;
    }
  }
  return out;
}

bool StartsWithEvent(const char* s) {
  __try {
    return s && std::strncmp(s, "EVENT_", 6) == 0 && !std::strchr(s, '/');
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

int FindEventId(const char* const* names, int count, const char* want) {
  __try {
    for (int i = 0; i < count; ++i)
      if (names[i] && std::strcmp(names[i], want) == 0) return i;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
  }
  return -1;
}

// Eventos del pleito: la tabla de vistos y los ids por nombre (igual que
// EventSelector). IsEventSeen(id) tiene una gemela que lee otra tabla; la buena
// es la que el juego también escribe (su RVA aparece en el código).
void FindQuarrel() {
  const uint8_t* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  const uint8_t* seen = nullptr;
  int count = 0;
  for (uint8_t* p : FindAll("81 F9 ?? ?? 00 00 77 0F 48 63 C1 48 8D 0D ?? ?? ?? ?? 0F B6 04 08 C3")) {
    const uint8_t* table = aob::Rel32(p + 14);
    const auto rva = static_cast<uint32_t>(table - base);
    char pat[16];
    std::snprintf(pat, sizeof pat, "%02X %02X %02X %02X", rva & 0xFF, rva >> 8 & 0xFF, rva >> 16 & 0xFF, rva >> 24);
    if (FindAll(pat).empty()) continue;
    seen = table;
    count = Rd<int>(p, 2) + 1;
    break;
  }
  if (seen) {
    for (uint8_t* p : FindAll("81 F9 ?? ?? 00 00 77 0F 48 63 C1 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3")) {
      const auto* names = reinterpret_cast<const char* const*>(aob::Rel32(p + 14));
      if (Rd<int>(p, 2) + 1 != count || !StartsWithEvent(names[0])) continue;
      g_quarrelFrom = FindEventId(names, count, "EVENT_MM10_300");
      g_quarrelTo = FindEventId(names, count, "EVENT_MM10_430");
      if (g_quarrelFrom >= 0 && g_quarrelTo >= 0) break;
    }
  }
  if (g_quarrelFrom >= 0 && g_quarrelTo >= 0) g_seen = seen;
  else LOG("TwinFollow: no se encontraron los eventos del pleito; en ese capítulo se portará como siempre");
}

// Lo de ayudar a pegar. Si falta algo, solo se queda sin eso.
void HookHelp() {
  uint8_t* damage = aob::FindUnique("48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 8B 71 38 8B EA 48 8B F9 85 F6");
  uint8_t* run = aob::FindUnique("48 89 5C 24 08 55 48 8B EC 48 83 EC 60 48 83 7A 18 10 49 63 D8");
  // Cerebro del jugador, al pasar de un paso del ataque a otro: administrador de
  // scripts e id del modelo (+0x5F4), y cómo sabe que el paso ya terminó.
  uint8_t* mgr = aob::FindUnique("48 8B 2D ?? ?? ?? ?? 4C 89 74 24 50 48 8B 48 10 44 8B B1 F4 05 00 00 E8");
  uint8_t* queue = aob::FindUnique(
      "48 8B 43 20 48 8B 48 70 48 85 C9 74 07 E8 ?? ?? ?? ?? EB 04 48 83 C0 50 48 8B C8 4C 89 A4 24 90 00 00 00 E8 "
      "?? ?? ?? ??");
  uint8_t* gim = aob::FindUnique(
      "E8 ?? ?? ?? ?? 48 8B 58 18 48 8B 40 20 48 3B D8 74 ?? 66 0F 1F 44 00 00 48 8B 0B 83 79 38 21");
  // UserModeNormal::Update(self, cerebro, dt, giro): si +0x1B4 es 1, el ataque; si no, caminar.
  uint8_t* mode = aob::FindUnique("40 55 53 48 8D 6C 24 B8 48 81 EC 48 01 00 00 83 BA B4 01 00 00 01");
  uint8_t* window = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 60 48 8B D9 40 32 FF 48 8B 49 18 48 85 C9 0F 84 ?? ?? ?? ?? 48 8B 01 FF 90 40 01 00 "
      "00 83 F8 01");
  uint8_t* site = aob::FindUnique("E8 ?? ?? ?? ?? 84 C0 74 15 48 8D 54 24 30 48 8B CB E8 ?? ?? ?? ?? 0F 10 00 0F 11 44 24 20");
  if (site && window && aob::Rel32(site + 1) == window) g_hitWindowRet = site + 5;
  if (gim) {
    const uint8_t* get = aob::Rel32(gim + 1);
    if (get[0] == 0x48 && get[1] == 0x8B && get[2] == 0x05 && get[7] == 0xC3)
      g_gimMgr = reinterpret_cast<uint8_t* const*>(aob::Rel32(get + 3));
  }
  if (!damage || !run || !mgr || !queue || !g_gimMgr || !mode || !g_hitWindowRet) {
    LOG("TwinFollow: no se encontró lo de ayudar a pegar (daño=%p script=%p admin=%p cola=%p objetos=%p cerebro=%p "
        "golpe=%p); no ayudará",
        damage, run, mgr, queue, g_gimMgr, mode, g_hitWindowRet);
    return;
  }
  // EquipFieldWeapon(jugador), que llama el cambio de gemela del taller: el arma
  // del miembro que es la líder, en el modelo del jugador.
  if (auto* swap = reinterpret_cast<uint8_t*>(g_swapFn); swap && swap[0xEF] == 0xE8) {
    uint8_t* f = aob::Rel32(swap + 0xF0);
    static const uint8_t kScene[] = {0x4C, 0x8B, 0x40, 0x50};  // mov r8, [rax+0x50]
    if (f[0x14] == 0xE8 && f[0x1E] == 0xE8 && f[0x2D] == 0xE8 && f[0x3D] == 0xE8 &&
        std::memcmp(f + 0x39, kScene, sizeof kScene) == 0) {
      g_member = reinterpret_cast<Member_t>(aob::Rel32(f + 0x15));
      g_equipItem = reinterpret_cast<EquipItem_t>(aob::Rel32(f + 0x1F));
      g_sceneOwner = reinterpret_cast<GetPtr_t>(aob::Rel32(f + 0x2E));
      g_equip = reinterpret_cast<Equip_t>(aob::Rel32(f + 0x3E));
      // ResumeField: al volver de la pelea, NPCs a la escena del campo y luego el jugador con su arma.
      uint8_t* resume = aob::FindUnique(
          "48 89 5C 24 08 57 48 83 EC 30 48 8B F9 33 D2 48 8B 49 10 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? "
          "48 8B 47 10 48 8B 58 10 48 8B CB E8");
      if (!resume ||
          !Hook(f, reinterpret_cast<void*>(&HkFieldWeapon), reinterpret_cast<void**>(&g_origFieldWeapon),
                "EquipFieldWeapon") ||
          !Hook(resume, reinterpret_cast<void*>(&HkResume), reinterpret_cast<void**>(&g_origResume), "ResumeField"))
        g_equip = nullptr;  // sin saber cuándo volver a ponérselo, mejor sin bastón
    }
  }
  if (!g_equip) LOG("TwinFollow: no se encontró cómo ponerle el bastón a Lydie; pegará sin él");
  g_runScript = reinterpret_cast<RunScript_t>(run);
  g_scriptMgr = reinterpret_cast<void* const*>(aob::Rel32(mgr + 3));
  g_queueLeaf = reinterpret_cast<QueueLeaf_t>(aob::Rel32(queue + 14));
  g_queueEmpty = reinterpret_cast<QueueEmpty_t>(aob::Rel32(queue + 36));
  if (!Hook(mode, reinterpret_cast<void*>(&HkUserMode), reinterpret_cast<void**>(&g_origUserMode), "el cerebro") ||
      !Hook(window, reinterpret_cast<void*>(&HkHitWindow), reinterpret_cast<void**>(&g_origHitWindow), "el golpe") ||
      !Hook(damage, reinterpret_cast<void*>(&HkDamage), reinterpret_cast<void**>(&g_origDamage), "el daño"))
    return;
  g_helpReady = true;
  LOG("TwinFollow: ayudar a pegar listo (daño exe+0x%llX, script exe+0x%llX, pleito %d a %d)",
      static_cast<unsigned long long>(Rva(damage)), static_cast<unsigned long long>(Rva(run)), g_quarrelFrom,
      g_quarrelTo);
}

bool FindGame() {
  // NpcMgr::Update(mgr, ctx): ctx+0x1C = dt; recorre +0x18..+0x20 llamando Update de cada NPC.
  uint8_t* upd = aob::FindUnique("48 8B E9 0F 29 74 24 20 48 81 C1 ?? ?? 00 00 48 8B DA E8 ?? ?? ?? ?? F3 0F 10 73 1C");
  if (upd) {
    upd -= 0x18;
    static const uint8_t kProlog[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10};
    if (std::memcmp(upd, kProlog, sizeof kProlog) != 0) upd = nullptr;
  }
  // Comando de evento ECT_FIELDMAP_CHARA_ADDITION: estado = f(); AddNpc(mgr, id, estado, 0).
  uint8_t* add = aob::FindUnique("E8 ?? ?? ?? ?? 49 8B 4E 10 45 33 C9 44 8B C0 8B D7 E8 ?? ?? ?? ?? E9");
  // SetPosition(chr, &pos): cerebro, posición (+0xA0 en Lydie), modelo y sombra (el mismo que DebugUnlock).
  uint8_t* setPos = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 20 48 8B D9 48 8B FA 48 8B 49 18 48 85 C9 74 ?? E8 ?? ?? ?? ?? 0F 10 07 48 8B 53 "
      "10 0F 11 83 ?? ?? 00 00");
  if (setPos) std::memcpy(&g_posOff, setPos + 40, 4);
  // SetMotion(chr, motion, sub, blend, loop, restart): la que usa el cerebro del jugador para caminar y correr.
  uint8_t* motion = aob::FindUnique(
      "40 53 48 83 EC 30 48 8B D9 0F B6 4C 24 68 84 C9 74 0A 48 8B 43 30 48 89 43 38 EB 0A 48 8B 43 38 48 39 43 30 75");
  // SetCollision(chr, on): la del comando ECT_FIELDMAP_CHARA_COLLISION_FLAG.
  uint8_t* coll = aob::FindUnique(
      "40 53 48 83 EC 20 0F B6 81 ?? ?? 00 00 48 8B D9 88 91 ?? ?? 00 00 3A D0 74 ?? 48 83 79 20 00 74");
  // Estado del campo: GetStateMgr() (mov rax,[rip+d]; ret) y la función que lee el de arriba.
  uint8_t* state = aob::FindUnique("E8 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 83 F8 09 74 04 32 DB EB 02 B3 01");

  if (!upd || !add || !setPos || !motion || g_posOff < 0x40 || g_posOff > 0x400) {
    LOG("TwinFollow: no es Lydie & Suelle o no se encontró lo necesario (NpcMgr::Update=%p AddNpc=%p "
        "SetPosition=%p SetMotion=%p); no hace nada",
        upd, add, setPos, motion);
    return false;
  }
  g_npcState = reinterpret_cast<GetInt_t>(aob::Rel32(add + 1));
  g_addNpc = reinterpret_cast<AddNpc_t>(aob::Rel32(add + 18));
  // AddNpcIfMissing: (¿es la líder? ¿ya está?) y luego CreateNpc(mgr, id, estado, extra, 0, null, &pos, 1).
  uint8_t* createNpc = nullptr;
  if (const auto* a = reinterpret_cast<const uint8_t*>(g_addNpc); a[0x84] == 0xE8) {
    createNpc = aob::Rel32(const_cast<uint8_t*>(a) + 0x85);
    static const uint8_t kCreate[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x70, 0x18, 0x48, 0x89, 0x78, 0x20};
    if (std::memcmp(createNpc, kCreate, sizeof kCreate) != 0) createNpc = nullptr;
  }
  g_setPos = reinterpret_cast<SetPos_t>(setPos);
  g_setMotion = reinterpret_cast<SetMotion_t>(motion);
  g_setColl = reinterpret_cast<SetColl_t>(coll);
  if (state) {
    const uint8_t* get = aob::Rel32(state + 1);
    const uint8_t* top = aob::Rel32(state + 9);
    // La réplica de TopState() asume este código exacto.
    static const uint8_t kTop[] = {0x48, 0x8B, 0x51, 0x08, 0x4C, 0x8B, 0x41, 0x20, 0x48, 0x85, 0xD2, 0x74,
                                   0x03, 0x48, 0x8B, 0x12, 0x48, 0x8B, 0x42, 0x10, 0x49, 0x8B, 0xC8};
    if (get[0] == 0x48 && get[1] == 0x8B && get[2] == 0x05 && get[7] == 0xC3 &&
        std::memcmp(top, kTop, sizeof kTop) == 0)
      g_stateMgr = reinterpret_cast<uint8_t* const*>(aob::Rel32(get + 3));
  }
  if (!g_stateMgr) LOG("TwinFollow: no se encontró el estado del campo; no se quitará en los eventos");

  // Burbuja de FMPlayer: la crea (player+0x1C8 = new; jmp Attach(b, modelo, 3, 0)) y la quita
  // (GetEffOwner(); Detach(modelo, idx, [owner+8])).
  uint8_t* bubNew = aob::FindUnique("48 89 83 C8 01 00 00 45 8D 41 03 48 8B 5C 24 40 48 83 C4 30 5F E9");
  uint8_t* bubDel = aob::FindUnique(
      "48 8B 99 C8 01 00 00 E8 ?? ?? ?? ?? 48 8B 0B 48 85 C9 74 ?? 4C 8B 40 08 8B 53 10 E8");
  if (bubNew && bubDel) {
    uint8_t* attach = aob::Rel32(bubNew + 22);
    uint8_t* owner = aob::Rel32(bubDel + 8);
    static const uint8_t kAttach[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10};
    if (std::memcmp(attach, kAttach, sizeof kAttach) == 0 && owner[0] == 0x48 && owner[1] == 0x8B &&
        owner[2] == 0x05 && owner[7] == 0xC3) {
      g_bubbleAttach = reinterpret_cast<BubbleAttach_t>(attach);
      g_effDetach = reinterpret_cast<EffDetach_t>(aob::Rel32(bubDel + 28));
      g_effOwner = reinterpret_cast<GetPtr_t>(owner);
    }
  }
  if (!g_bubbleAttach) LOG("TwinFollow: no se encontró la burbuja del jugador; bajo el agua irá sin ella");
  if (!g_setColl) LOG("TwinFollow: no se encontró SetCollision; la gemela tendrá colisión");

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("TwinFollow: MH_Initialize falló (%s)", MH_StatusToString(mh));
    return false;
  }
  MH_STATUS st = MH_CreateHook(upd, reinterpret_cast<void*>(&HkNpcUpdate), reinterpret_cast<void**>(&g_origUpdate));
  if (st == MH_OK) st = MH_EnableHook(upd);
  if (st != MH_OK) {
    LOG("TwinFollow: no se pudo enganchar NpcMgr::Update (%s)", MH_StatusToString(st));
    return false;
  }
  // Comandos ECT_FIELDMAP_CHARA_*: campo = GetFieldMap(); switch (args[0] - 0x71000003).
  if (uint8_t* cmd = aob::FindUnique("40 55 53 41 56 48 8D 6C 24 ?? 48 81 EC ?? ?? 00 00 48 8B DA E8 ?? ?? ?? ?? "
                                     "4C 8B 03 4C 8B F0 41 8B 08 81 C1 FD FF FF 8E")) {
    g_fieldMap = reinterpret_cast<uint8_t* (*)()>(aob::Rel32(cmd + 21));
    st = MH_CreateHook(cmd, reinterpret_cast<void*>(&HkCharaCmd), reinterpret_cast<void**>(&g_origCharaCmd));
    if (st == MH_OK) st = MH_EnableHook(cmd);
    if (st != MH_OK) LOG("TwinFollow: no se pudo enganchar los comandos de evento (%s)", MH_StatusToString(st));
  } else {
    LOG("TwinFollow: no se encontraron los comandos de evento; un evento podría usar a la gemela del plugin");
  }
  // CreateMapNpcs(mgr, tipo de campo, modo): crea los NPCs del mapa al cargarlo.
  if (uint8_t* mapNpcs = aob::FindUnique("48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 50 "
                                          "48 8B 1D ?? ?? ?? ?? 41 8B F0 8B EA 4C 8B F1 48 8B 7B 28 48 8B 5B 20")) {
    st = MH_CreateHook(mapNpcs, reinterpret_cast<void*>(&HkMapNpcs), reinterpret_cast<void**>(&g_origMapNpcs));
    if (st == MH_OK) st = MH_EnableHook(mapNpcs);
    if (st != MH_OK) LOG("TwinFollow: no se pudo enganchar CreateMapNpcs (%s)", MH_StatusToString(st));
  } else {
    LOG("TwinFollow: no se encontró CreateMapNpcs; aparecerá al empezar el mapa");
  }
  // Enemigos que te persiguen (ver FindChaser): el administrador donde FMStateNormal
  // revisa si le pegaste a uno, la bandera de getIsRange (va justo después de
  // getIsJudgeRange) y el rayo contra el mapa (lo usa la cámara).
  if (uint8_t* p = aob::FindUnique("48 8B 41 18 0F B6 40 ?? C3 CC CC CC CC CC CC CC 48 8B 41 18 0F B6 40 ?? C3"))
    g_chasingOff = p[0x17];
  if (uint8_t* p = aob::FindUnique("E8 ?? ?? ?? ?? 0F B6 D8 E8 ?? ?? ?? ?? 48 8B C8 0F B6 D3 E8 ?? ?? ?? ?? 84 C0 75")) {
    uint8_t* get = aob::Rel32(p + 9);
    if (get[0] == 0x48 && get[1] == 0x8B && get[2] == 0x05 && get[7] == 0xC3 &&
        aob::FindIn(aob::Rel32(p + 20), 0x180, "80 BE DC 00 00 00 00 0F 84"))
      g_charaMgr = reinterpret_cast<GetPtr_t>(get);
  }
  if (uint8_t* ray = aob::FindUnique(
          "E8 ?? ?? ?? ?? 41 0F 28 DC C7 44 24 20 ?? ?? 00 00 4C 8D 44 24 58 48 8D 55 80 48 8B 48 60 E8 ?? ?? ?? ?? "
          "80 7D A8 00")) {
    g_worldOwner = reinterpret_cast<GetPtr_t>(aob::Rel32(ray + 1));
    g_raycast = reinterpret_cast<Raycast_t>(aob::Rel32(ray + 31));
  }
  if (!g_charaMgr || !g_chasingOff || !g_raycast)
    LOG("TwinFollow: no se encontró cómo ver a los enemigos o las paredes (enemigos=%p persigue=+0x%X rayo=%p); si "
        "te persiguen, ella sigue detrás",
        reinterpret_cast<void*>(g_charaMgr), g_chasingOff, reinterpret_cast<void*>(g_raycast));
  HookSwap(createNpc);
  FindQuarrel();
  HookHelp();
  LOG("TwinFollow: listo. NpcMgr::Update exe+0x%llX, AddNpc exe+0x%llX, SetMotion exe+0x%llX, estado %s",
      static_cast<unsigned long long>(Rva(upd)), static_cast<unsigned long long>(Rva(g_addNpc)),
      static_cast<unsigned long long>(Rva(motion)), g_stateMgr ? "sí" : "no");
  return true;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  // El loader de Lydie tiene otra cosa en el lugar de SetPluginDescription (choque de la API v3).
  if (BarrelHasPluginDescription(api) && InLoader(api, reinterpret_cast<const void*>(api->SetPluginDescription)))
    api->SetPluginDescription("TwinFollow",
                              "The twin you are not playing walks behind you in the field, "
                              "with her own walk and run animations.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  g_enabled = GetPrivateProfileIntW(L"TwinFollow", L"Enabled", 1, ini.c_str()) != 0;
  g_distance = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"TwinFollow", L"Distance", 150, ini.c_str())), 80,
                          400);
  g_swapEnabled = GetPrivateProfileIntW(L"TwinFollow", L"SwapInField", 1, ini.c_str()) != 0;
  g_helpEnabled = GetPrivateProfileIntW(L"TwinFollow", L"HelpBreak", 1, ini.c_str()) != 0;
  if (!FindGame()) return;

  if (BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = "TwinFollow";
    o.section = L"TwinFollow";
    o.key = L"Enabled";
    o.label = "Enabled";
    o.help = "";
    o.value = g_enabled.load() ? 1 : 0;
    o.onChange = &OnEnabled;
    g_enabledId = api->AddOption(&o);

    BarrelOption d{};
    d.size = sizeof d;
    d.type = BARREL_OPTION_INT;
    d.plugin = "TwinFollow";
    d.section = L"TwinFollow";
    d.key = L"Distance";
    d.label = "Distance";
    d.help = "Behind you, in cm.";
    d.value = g_distance.load();
    d.minValue = 80;
    d.maxValue = 400;
    d.step = 10;
    d.onChange = &OnDistance;
    api->AddOption(&d);

    if (g_swapFn) {
      BarrelOption s{};
      s.size = sizeof s;
      s.type = BARREL_OPTION_BOOL;
      s.plugin = "TwinFollow";
      s.section = L"TwinFollow";
      s.key = L"SwapInField";
      s.label = "Change twins in the field";
      s.help = "While standing still, the button bar offers Change Character: you take over the other twin "
               "on the spot.";
      s.value = g_swapEnabled.load() ? 1 : 0;
      s.onChange = &OnSwap;
      api->AddOption(&s);
    }
    if (g_helpReady) {
      BarrelOption h{};
      h.size = sizeof h;
      h.type = BARREL_OPTION_BOOL;
      h.plugin = "TwinFollow";
      h.section = L"TwinFollow";
      h.key = L"HelpBreak";
      h.label = "Twin helps you break things";
      h.help = "When you keep hitting an object with a life bar. You still land the last hit, and you get the "
               "items from her hits as well.";
      h.value = g_helpEnabled.load() ? 1 : 0;
      h.onChange = &OnHelp;
      api->AddOption(&h);
    }
  }
}
