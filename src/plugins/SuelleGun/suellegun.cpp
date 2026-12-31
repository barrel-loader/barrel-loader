// SuelleGun — Suelle saca sus pistolas en el campo (Atelier Lydie & Suelle DX).
//
// Un botón las saca y las guarda. Con ellas afuera la cámara se pone sobre su
// hombro con una mira, ella camina despacio sin dejar de apuntar, y disparar
// rompe a distancia lo mismo que se rompe a patadas. Solo con Suelle: con Lydie no hace nada. La patada no
// se toca; esto va aparte.
//
// Cómo funciona (direcciones del exe de PC solo como referencia; aquí todo sale
// de patrones y de los nombres de las clases, RTTI):
//   - Animación: la 1300 ("Shot"), puesta con Play(modelo, número, ...) como lo
//     hace AnimViewer. Su línea de tiempo (action_dope_list.xml, a 60 cuadros por
//     segundo) enseña las dos pistolas desde el cuadro 0 y dispara en el 28 y en
//     el 44. Se congela justo antes de cada uno y cada tiro la deja correr.
//   - Daño: no se escribe la vida a mano. Se usa el golpe del propio juego,
//     FMGimmickBehaviorWandAction::Check (0x1E5AD0): efecto, sonido, barra de
//     vida, animación de romperse y las cosas que suelta. Ese código pide tres
//     cosas que aquí se le prestan solo durante esa llamada: que el objeto sea
//     "el de enfrente" (administrador+0x10), que la jugadora esté en el momento
//     del golpe (tres campos de su cerebro) y que quede a su alcance (lugar 47
//     de la vtable del objeto). Al terminar se regresa todo.
//   - Trabada después del golpe: el último paso de la reacción del objeto
//     (FMGimmickReactCmpAfterCollect, lugar 6 = 0x1F24D0) termina enseguida si
//     el ataque sigue corriendo (cerebro+0x1B4, lo lleva el script del golpe), y
//     si no, espera a que termine la animación, que ya es el reposo: una vuelta
//     entera, 2.7 s. Un tiro no corre ese script, así que siempre caía ahí. Con
//     las pistolas afuera se le presta "atacando" solo durante esa pregunta.
//   - Resplandor: los efectos de la 1300 salen de action_dope_list.xml, que el
//     juego tiene en memoria. Mientras están afuera se achican ahí, y al
//     guardarlas se regresan: en batalla se ven como siempre.
//   - Bala: se dibuja encima, desde la punta de la pistola hasta donde da la mira.
//   - Enemigos: un tiro no quita vida, los provoca. FMBrainEnemy pregunta si te
//     alcanza a ver (lugar 21) y si sigues cerca de su lugar (lugar 22); de eso
//     depende que corra su guion de perseguirte. Al que le pegas se le contesta
//     que sí un rato, y te persigue como siempre: si te alcanza, hay batalla.
//     Los comunes que están varios niveles abajo caen de ese tiro (defeat.cpp).
//     Y si te escondes detrás de algo corto, lo brincan (leap.cpp).
//   - Caminar: la mueve el juego (FMBrainUser::UserModeNormal, lugar 1), con la
//     velocidad de apuntar prestada durante esa llamada y sin dejarle cambiar la
//     animación (modelo+0x600 en -1: Play no hace nada). Las piernas se encajan al
//     armar la pose (Chara, lugar 35 de su segunda vtable): se arma una vez con la
//     11, la de caminar, y otra con la 1300, y se juntan (pose.cpp). Ahí mismo se
//     inclina el torso hacia arriba o abajo, a donde da la mira.
//   - Correr: con el botón de correr del juego va a su velocidad de correr, y
//     las piernas salen de la 21 (la de correr en el campo) en vez de la 11.
//   - Pisadas: el juego las suelta según el número y el tiempo de la animación que
//     trae, y con la 1300 no suena ninguna. Se le prestan los de las piernas (HkFeet).
//   - Globos de "Recolectar" y "Hablar": con las pistolas afuera ningún punto es
//     "el más cercano" (lugar 33 de los FMGimmick) ni ella puede platicar (lugar 25
//     de su cerebro), y el juego los quita solo, como cuando te alejas.
//   - Pared en medio: el mismo rayo que usa la cámara del campo (0x7238F0).
//   - La tumba de su mamá: a ella no. La bala rebota en la lápida y le pega a quien
//     disparó: cae (1030 y 1031, las de quedar fuera de combate), sin botón que la
//     salve, y el juego recibe una derrota de las suyas (grave.cpp).
//   - Cámara: después de CameraCFieldMap::Update (lugar 4) se cambian el ojo y
//     el punto que mira, y antes del siguiente se le regresan los suyos. La
//     dirección es la de la cámara del juego, así que se apunta con el ratón o la
//     palanca derecha como siempre, y ModernFeatures y CameraAssist siguen igual.
//
// No se engancha código del exe, solo vtables (más Present y la entrada, como
// otros plugins): TwinFollow busca varias de estas funciones por sus bytes y
// carga después de este.
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <xinput.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>

#include "aob.h"
#include "barrel.h"
#include "base.h"
#include "defeat.h"
#include "gfx.h"
#include "grave.h"
#include "leap.h"
#include "notice.h"
#include "pose.h"

namespace {

using namespace sg;

const BarrelAPI* g_api = nullptr;
#define LOG(...) g_api->Log(__VA_ARGS__)

uint8_t* ExeBase() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }
unsigned long long Rva(const void* p) {
  return p ? static_cast<unsigned long long>(static_cast<const uint8_t*>(p) - ExeBase()) : 0;
}

// ---------------------------------------------------------------------------
// Opciones
// ---------------------------------------------------------------------------

std::atomic<bool> g_enabled{true};
std::atomic<int> g_key{'G'};
std::atomic<bool> g_padButton{true};
std::atomic<int> g_damage{2};
std::atomic<int> g_weak{5};                                        // niveles de diferencia para caer de un tiro
std::atomic<int> g_range{30};                                      // metros
std::atomic<int> g_flash{25};                                      // % del resplandor del juego
std::atomic<int> g_walk{180};                                      // cm por segundo
std::atomic<int> g_graves{grave::kMother};                         // qué tumbas regresan el tiro
std::atomic<int> g_camBack{165}, g_camSide{-45}, g_camHeight{130};  // cm; lado negativo = hombro izquierdo, que va con la pose de la 1300
// Cuadros de la 1300 (a 60 por segundo) donde se queda quieta. Solo en el ini.
int g_holdA = 26, g_holdB = 42, g_lastFrame = 60;

bool MenuOpen() { return BarrelHasOptions(g_api) && g_api->IsMenuOpen(); }

// NoHUD, "Hide mod text too" (include/barrel_hud.h de la rama de NoHUD).
bool ModTextHidden() {
  using Fn = int (*)();
  static std::atomic<Fn> fn{nullptr};
  Fn f = fn.load(std::memory_order_relaxed);
  if (!f) {
    HMODULE mod = GetModuleHandleW(L"NoHUD.dll");
    f = mod ? reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(mod, "BarrelModTextHidden"))) : nullptr;
    if (!f) return false;
    fn.store(f, std::memory_order_relaxed);
  }
  return f() != 0;
}

// ---------------------------------------------------------------------------
// Juego
// ---------------------------------------------------------------------------

using PlayModel_t = void (*)(uint8_t* model, int id, int div, float blend, bool noObjects);
using GetPtr_t = uint8_t* (*)();
struct Ray {
  float from[4], dir[4];
};
struct RayHit {
  float at[4], normal[4];
  void* object;
  bool hit;
  uint8_t pad[7];
};
static_assert(offsetof(RayHit, hit) == 0x28 && sizeof(RayHit) == 0x30);
using Raycast_t = RayHit* (*)(uint8_t* world, RayHit* out, const Ray* ray, float len, uint32_t mask);
struct SoundArgs {  // como la llena el juego para un sonido sin lugar (0x154A60)
  int id;
  float volume;
  int zero8, zeroC;
  int slot;
  int zero14, zero18;
  float pan;
  int zero20[4];
};
static_assert(offsetof(SoundArgs, slot) == 0x10 && offsetof(SoundArgs, pan) == 0x1C);
using PlaySound_t = int (*)(SoundArgs*);
using SetVisible_t = void (*)(uint8_t* node, bool show, int);

PlayModel_t g_play = nullptr;
uint8_t* const* g_playerPtr = nullptr;
uint8_t* const* g_gimMgr = nullptr;
GetPtr_t g_worldOwner = nullptr;  // [resultado+0x60] = mundo de colisiones
Raycast_t g_raycast = nullptr;
uint32_t g_rayMask = 0;
PlaySound_t g_playSound = nullptr;
int g_shotSound = -1;
int g_stoneSound = -1, g_hurtSound = -1;  // la bala en la lápida, y en ella

void** g_brainVt = nullptr;  // FMBrainUser
void** g_wandVt = nullptr;   // FMGimmickBehaviorWandAction
uint32_t g_brainTime = 0, g_brainAttacking = 0, g_brainAttack = 0;  // leídos de sus funciones
void** g_waitVt = nullptr;   // FMGimmickReactCmpAfterCollect
using GetAct_t = uint8_t* (*)(uint8_t* list, int chara, int act);
GetAct_t g_getAct = nullptr;           // acción de action_dope_list.xml, o null
uint8_t* const* g_actList = nullptr;
uint32_t g_actChara = 0;               // campo del modelo: su renglón de charabase.xml, para esa lista
uint32_t g_playerFinish = 0;  // byte del jugador: "ya puede rematar"
uint8_t* const* g_npcMgr = nullptr;
void** g_enemyBrainVt = nullptr;  // FMBrainEnemy; null = no se provoca a nadie
int g_hitSound = -1;

// Personaje.
uint32_t g_charaOff = 0, g_visibleOff = 0, g_weapons = 0, g_objects = 0;
size_t g_setVisibleSlot = 0;
// Objetos del campo.
constexpr size_t kGimMgrCurrent = 0x10, kGimMgrBegin = 0x18, kGimMgrEnd = 0x20;
constexpr size_t kGimBehaviors = 0x60, kGimPos = 0xD0, kGimHeight = 0xE4, kGimRadius = 0xFC;
constexpr size_t kVtGimActive = 8, kVtGimInRange = 47, kVtGimDamage = 60, kVtGimHp = 63;
constexpr size_t kBehaviorOwner = 8, kVtGimDistance = 33;
constexpr size_t kVtCanTalk = 25;  // del cerebro de la jugadora
void** g_gimVt = nullptr;          // FMGimmickBase
GetPtr_t g_hud = nullptr;          // pantalla del campo
using DropButton_t = void (*)(uint8_t* hud, bool always);
DropButton_t g_dropButton = nullptr;  // quita el globo del botón de acción
// Enemigos: los mismos campos con que el juego revisa si les pegaste (0x294F70).
constexpr size_t kNpcEnemies = 0x58, kNpcEnemiesEnd = 0x60;
constexpr size_t kEnemyRadius = 0xC8, kEnemyHeight = 0xD0, kEnemyActive = 0xDC, kEnemyHittable = 0xE0;
constexpr size_t kVtEnemyKind = 28, kKindSeenScript = 0x30;  // renglón de su tipo: guion para cuando te ve
constexpr size_t kVtThinkMode = 6, kVtMoveSpeed = 10, kVtSeesYou = 21, kVtNearHome = 22, kBrainPlace = 0x78;
// Caminar mientras apunta (ver FindWalk y HkWalk). Todo sale de patrones.
void** g_modeVt = nullptr;  // FMBrainUser::UserModeNormal; null = se queda quieta
void** g_poseVt = nullptr;  // la segunda vtable de Chara; null = sin piernas ni inclinarse
using BuildPose_t = void (*)(uint8_t* mc);
BuildPose_t g_buildPose = nullptr;
int g_poseAdjust = 0;  // de ese pedazo de Chara a su controlador de animación
uint32_t g_playOff = 0, g_chrMotion = 0, g_brainSpeed = 0, g_brainRun = 0;
uint32_t g_brainDash = 0;  // el botón de correr está apretado (o prendido): va a 1.5
constexpr size_t kBrainMove = 0x54;  // lo que se mueve en este cuadro
constexpr size_t kMcPrevId = 0x40, kMcModel = 0x1A0, kMcFace = 0x238;
constexpr size_t kMcSize = 0x240;
constexpr int kWalk = 11;
// Correr: las piernas de la 21, la de correr en el campo (la que pone el juego
// pasando de 0.6 de la velocidad). El torso sigue apuntando, como al caminar.
constexpr int kRunLegs = 21;
constexpr size_t kVtPose = 35;
// Cámara (ver DebugUnlock/freecam.cpp).
constexpr size_t kCamEye = 0x10, kCamTarget = 0x20, kCamFov = 0x148;

constexpr int kShot = 1300;
constexpr int kFalling = 1030, kLying = 1031;  // cae de espaldas y se queda tirada
constexpr int kAttackFinish = 4;    // remate: es el que puede dejar el objeto sin vida
constexpr float kFinishHit = 0.3f;  // segundo del remate de Suelle en que pega (0.25 a 0.4167)

struct Player {
  uint8_t* chr = nullptr;
  uint8_t* model = nullptr;
};
// La jugadora si es Suelle; si no, vacío.
Player Suelle() {
  __try {
    uint8_t* chr = g_playerPtr ? *g_playerPtr : nullptr;
    uint8_t* model = chr ? Rd<uint8_t*>(chr, kChrModel) : nullptr;
    if (!model || Rd<int>(model, g_charaOff) != 1) return {};
    return {chr, model};
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return {};
  }
}

V3 PlayerPos(const Player& p) { return Vec(ModelVec(p.model, 0x50)); }
float PlayerYaw(const Player& p) { return ModelVec(p.model, 0x60)[1]; }
int MotionId(const Player& p) { return Rd<uint16_t>(p.model, kMc + kMcId); }

uint8_t* Brain(const Player& p) {
  uint8_t* brain = Rd<uint8_t*>(p.chr, kChrBrain);
  return brain && Rd<void**>(brain, 0) == g_brainVt ? brain : nullptr;
}

// --- Pistolas a la vista (igual que los objetos en la mano de AnimViewer) ---

constexpr int kMaxObjs = 64;
struct ObjState {
  uint8_t* model;
  bool visible;
};
ObjState g_before[kMaxObjs];
int g_beforeCount = 0;
uint8_t* g_guns[8];  // lo que la 1300 hizo aparecer
int g_gunCount = 0;
bool g_gunsLooked = false;

bool ObjVisible(const uint8_t* m) { return m[VirtualBase(m) + static_cast<int>(g_visibleOff)] != 0; }
void ShowObj(uint8_t* m, bool show) {
  if (ObjVisible(m) == show) return;
  uint8_t* node = m + 8 + VirtualBase(m);
  Rd<SetVisible_t*>(node, 0)[g_setVisibleSlot](node, show, 0);
}

int HeldObjects(uint8_t* model, uint8_t* (&out)[kMaxObjs]) {
  int n = 0;
  const uint32_t lists[] = {g_objects, g_weapons};
  for (const uint32_t v : lists) {
    auto** p = Rd<uint8_t**>(model, v);
    auto** last = Rd<uint8_t**>(model, v + 8);
    for (; p && p < last && n < kMaxObjs; ++p)
      if (*p) out[n++] = *p;
  }
  return n;
}

void SnapshotObjects(uint8_t* model) {
  uint8_t* c[kMaxObjs];
  g_beforeCount = HeldObjects(model, c);
  for (int i = 0; i < g_beforeCount; ++i) g_before[i] = {c[i], ObjVisible(c[i])};
  g_gunCount = 0;
  g_gunsLooked = false;
}

bool WasVisible(const uint8_t* m) {
  for (int i = 0; i < g_beforeCount; ++i)
    if (g_before[i].model == m) return g_before[i].visible;
  return false;
}

// Los que aparecieron desde la foto.
void FindGuns(uint8_t* model) {
  uint8_t* c[kMaxObjs];
  const int n = HeldObjects(model, c);
  g_gunCount = 0;
  for (int i = 0; i < n && g_gunCount < 8; ++i)
    if (ObjVisible(c[i]) && !WasVisible(c[i])) g_guns[g_gunCount++] = c[i];
}

void KeepGuns(uint8_t* model) {
  if (!g_gunCount) return;
  uint8_t* c[kMaxObjs];
  const int n = HeldObjects(model, c);
  for (int i = 0; i < n; ++i)
    for (int k = 0; k < g_gunCount; ++k)
      if (c[i] == g_guns[k]) ShowObj(c[i], true);
}

void ResetObjects(uint8_t* model) {
  uint8_t* c[kMaxObjs];
  const int n = HeldObjects(model, c);
  for (int i = 0; i < n; ++i) ShowObj(c[i], WasVisible(c[i]));
  g_gunCount = 0;
}

enum class Gun { Away, Draw, Ready, Shot };
Gun g_gun = Gun::Away;
bool g_second = false;  // la siguiente es la otra pistola

// --- Resplandor del disparo ---

// Una acción de action_dope_list.xml (trae sus efectos), o null.
uint8_t* ActionOf(uint8_t* model, int id) {
  uint8_t* list = g_getAct ? *g_actList : nullptr;
  return list ? g_getAct(list, Rd<int>(model, g_actChara), id) : nullptr;
}

constexpr int kFirstFire = 26;  // lo de antes (el polvo de los pies) no se toca

struct EfBefore {
  uint8_t* ef;
  V3 pos, scale;
  uint8_t active;
  bool second;  // de cuál de los dos tiros de la 1300
};
EfBefore g_efs[16];
int g_efCount = 0;
int g_flashNow = -1;  // el valor puesto, o -1
V3 g_muzzle[2] = {{-6.67f, 105.96f, 102.21f}, {10.46f, 108.11f, 86.66f}};  // punta de cada pistola, en el modelo

void RestoreFlash() {
  __try {
    for (int i = 0; i < g_efCount; ++i) {
      Put(reinterpret_cast<float*>(g_efs[i].ef + kEfPos), g_efs[i].pos);
      Put(reinterpret_cast<float*>(g_efs[i].ef + kEfScale), g_efs[i].scale);
      g_efs[i].ef[kEfActive] = g_efs[i].active;
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    LOG("SuelleGun: excepcion al regresar los efectos");
  }
  g_efCount = 0;
  g_flashNow = -1;
}

// El juego suelta un efecto cuando el tiempo de la animación pasa por su cuadro, y
// si el tiempo retrocede cree que dio la vuelta y suelta todos los que faltan. Al
// sacarlas pasaba eso: se frena en el 26, el tiempo se pasa y se regresa. Por eso
// solo están prendidos los del tiro que va saliendo.
void GateFlash() {
  for (int i = 0; i < g_efCount; ++i)
    g_efs[i].ef[kEfActive] = g_flashNow > 0 && g_gun == Gun::Shot && g_efs[i].second == g_second ? g_efs[i].active : 0;
}

void ApplyFlash(uint8_t* model) {
  const int flash = g_flash.load();
  if (flash == g_flashNow) return;
  RestoreFlash();
  g_flashNow = flash;
  uint8_t* act = ActionOf(model, kShot);
  if (!act) return;
  auto* e = Rd<uint8_t*>(act, kActEfs);
  auto* end = Rd<uint8_t*>(act, kActEfs + 8);
  int first = 0, second = 0;
  for (; e && e < end && g_efCount < 16; e += kEfSize) {
    const int start = Rd<int>(e, kEfStart);
    if (start < kFirstFire) continue;
    auto* scale = reinterpret_cast<float*>(e + kEfScale);
    const V3 s = Vec(scale), at = Vec(reinterpret_cast<const float*>(e + kEfPos));
    // El primero de cada tiro está justo en la punta de la pistola.
    if (!first) first = start, g_muzzle[0] = at;
    else if (start > first && !second) second = start, g_muzzle[1] = at;
    g_efs[g_efCount++] = {e, at, s, e[kEfActive], start > first};
    Put(scale, s * (flash / 100.0f));
  }
  GateFlash();
  static bool logged = false;
  if (!logged) LOG("SuelleGun: %d efectos del disparo al %d %%", g_efCount, flash);
  logged = true;
}

// --- Rayo contra el mapa ---

// El primer choque con lo que diga la máscara: dónde y hacia dónde ve esa cara.
bool CastRay(V3 from, V3 dir, float len, uint32_t mask, V3* at, V3* normal) {
  if (!g_raycast || len < 1) return false;
  uint8_t* owner = g_worldOwner();
  uint8_t* world = owner ? Rd<uint8_t*>(owner, 0x60) : nullptr;
  if (!world) return false;
  alignas(16) Ray ray{{from.x, from.y, from.z, 0}, {dir.x, dir.y, dir.z, 0}};
  alignas(16) RayHit hit{};
  g_raycast(world, &hit, &ray, len, mask);
  *at = Vec(hit.at);
  *normal = Vec(hit.normal);
  return hit.hit;
}

// Distancia al primer choque, o -1 si no hay.
float RayDistance(V3 from, V3 dir, float len) {
  V3 at, normal;
  return CastRay(from, dir, len, g_rayMask, &at, &normal) ? Len(at - from) : -1;
}

// --- A qué se le puede disparar ---

int GimmickHp(uint8_t* g) { return reinterpret_cast<int (*)(uint8_t*)>(Rd<void**>(g, 0)[kVtGimHp])(g); }

// Por quién se pregunta si ya se le puede pegar (ver HkWandReady).
thread_local const uint8_t* tl_asking = nullptr;

// Lo que se rompe a golpes trae un FMGimmickBehaviorWandAction.
bool Breakable(uint8_t* g) {
  auto** b = Rd<uint8_t**>(g, kGimBehaviors);
  auto** e = Rd<uint8_t**>(g, kGimBehaviors + 8);
  bool wand = false;
  for (; b && b < e && !wand; ++b) wand = *b && Rd<void**>(*b, 0) == g_wandVt;
  if (!wand) return false;
  tl_asking = g;
  const bool active = reinterpret_cast<bool (*)(uint8_t*)>(Rd<void**>(g, 0)[kVtGimActive])(g);
  tl_asking = nullptr;
  return active && GimmickHp(g) > 0;
}

bool GimmickExists(const uint8_t* g) {
  uint8_t* mgr = *g_gimMgr;
  if (!mgr || !g) return false;
  auto** b = Rd<uint8_t**>(mgr, kGimMgrBegin);
  auto** e = Rd<uint8_t**>(mgr, kGimMgrEnd);
  for (; b && b < e; ++b)
    if (*b == g) return true;
  return false;
}

// --- Enemigos ---

bool EnemyExists(const uint8_t* enemy) {
  uint8_t* mgr = g_npcMgr ? *g_npcMgr : nullptr;
  if (!mgr || !enemy) return false;
  auto** b = Rd<uint8_t**>(mgr, kNpcEnemies);
  auto** e = Rd<uint8_t**>(mgr, kNpcEnemiesEnd);
  for (; b && b < e; ++b)
    if (*b == enemy) return true;
  return false;
}

// Su cerebro, si ahora mismo se le podría pegar.
uint8_t* EnemyBrain(const uint8_t* enemy) {
  if (!enemy[kEnemyActive] || !enemy[kEnemyHittable] || !Rd<uint8_t*>(enemy, kChrModel)) return nullptr;
  uint8_t* brain = Rd<uint8_t*>(enemy, kChrBrain);
  if (!brain || Rd<void**>(brain, 0) != g_enemyBrainVt) return nullptr;
  return reinterpret_cast<int (*)(uint8_t*)>(g_enemyBrainVt[kVtThinkMode])(brain) == 0 ? brain : nullptr;
}

const char* EnemyScript(uint8_t* enemy) {
  uint8_t* kind = reinterpret_cast<uint8_t* (*)(uint8_t*)>(Rd<void**>(enemy, 0)[kVtEnemyKind])(enemy);
  const char* s = kind ? Rd<const char*>(kind, kKindSeenScript) : nullptr;
  return s ? s : "";
}
// Los quietos (dragones, jefes) no traen guion de perseguir: a esos no se les cambia nada.
bool Chases(uint8_t* enemy) { return std::strstr(EnemyScript(enemy), "tracking") != nullptr; }

struct Provoked {
  const uint8_t *brain, *place;  // el lugar también: otro mapa puede reusar la memoria
  double until;
  int shots;
};
Provoked g_provoked[16] = {};
constexpr double kAngryMs = 12000;
std::atomic<int> g_angrySpeed{15};  // % de velocidad que gana con cada tiro
constexpr float kAngryTop = 3;      // veces su velocidad: más rápido se brincaría las paredes

const Provoked* AngerOf(const uint8_t* brain) {
  for (const Provoked& p : g_provoked)
    if (brain && p.brain == brain)
      return Rd<const uint8_t*>(brain, kBrainPlace) == p.place && g_api->NowMs() < p.until ? &p : nullptr;
  return nullptr;
}
void Provoke(const uint8_t* brain) {
  const double now = g_api->NowMs();
  const Provoked* before = AngerOf(brain);
  const int shots = before ? before->shots + 1 : 1;
  Provoked* use = &g_provoked[0];
  for (Provoked& p : g_provoked) {
    if (p.brain == brain) {
      use = &p;
      break;
    }
    if (p.until < use->until) use = &p;
  }
  *use = {brain, Rd<const uint8_t*>(brain, kBrainPlace), now + kAngryMs, shots};
}
bool IsProvoked(const uint8_t* brain) { return AngerOf(brain) != nullptr; }
void ForgetProvoked() {
  for (Provoked& p : g_provoked) p = {};
}

using BrainAsk_t = bool (*)(uint8_t* brain, const float* pos);
BrainAsk_t g_origSeesYou = nullptr, g_origNearHome = nullptr;
bool HkSeesYou(uint8_t* brain, const float* pos) { return IsProvoked(brain) || g_origSeesYou(brain, pos); }
bool HkNearHome(uint8_t* brain, const float* pos) { return IsProvoked(brain) || g_origNearHome(brain, pos); }

// La velocidad que piden los guiones (getMoveSpeed), cada vez que corrigen el rumbo.
using MoveSpeed_t = float (*)(uint8_t* brain);
MoveSpeed_t g_origMoveSpeed = nullptr;
float HkMoveSpeed(uint8_t* brain) {
  const float speed = g_origMoveSpeed(brain);
  const Provoked* p = AngerOf(brain);
  return p ? speed * std::min(1 + p->shots * g_angrySpeed.load() / 100.0f, kAngryTop) : speed;
}

// Los guiones que persiguen ponen el "!", y en su comentario le dicen "ícono de
// enojo" (怒りアイコン). El de enojo está en el juego, pero nadie lo pide.
using SetIcon_t = void (*)(uint8_t* enemy, int icon);
constexpr size_t kVtSetIcon = 18;
constexpr int kIconExclamation = 0x13, kIconAngry = 0x14;  // EMOTION_ICON_ENEMY_EX, _ANGRY
SetIcon_t g_origSetIcon = nullptr;
void HkSetIcon(uint8_t* enemy, int icon) {
  if (icon == kIconExclamation && IsProvoked(Rd<const uint8_t*>(enemy, kChrBrain))) icon = kIconAngry;
  g_origSetIcon(enemy, icon);
}
void AngryIcon(uint8_t* enemy) {
  if (g_origSetIcon) g_origSetIcon(enemy, kIconAngry);
}
std::atomic<bool> g_angryJump{true};  // brincan lo que tengan enfrente (leap.cpp)

// Algo que cruza la línea de la mira.
struct Target {
  uint8_t* obj = nullptr;
  bool enemy = false;
  bool reacts = false;  // se rompe o te persigue
  float dist = 0;       // del ojo
};

// El primero que cruza la línea de la mira, con un poco de ayuda a lo lejos. Los
// cilindros son más anchos que las cosas: si la línea solo pasa por la orilla de
// uno, gana el que tenga más al centro.
// Cuenta desde `skip`, que es donde está ella: lo que quede atrás no estorba.
Target FindTarget(V3 eye, V3 dir, float skip, float range) {
  Target best;
  float bestT = range + skip, bestRadius = 0, bestOff = 1;
  V3 bestPos;
  float lineOff = 1;
  // Si la línea cruza ese cilindro y le gana al mejor hasta ahora.
  const auto crosses = [&](V3 c, float radius, float height) {
    const V3 v = c - eye;
    const float t = Dot(v, dir);
    if (!(t > skip && t < range + skip)) return false;
    const V3 off = v - dir * t;
    const float help = 0.012f * t;
    const float r = std::clamp(radius, 25.0f, 400.0f), h = std::clamp(height / 2, 25.0f, 400.0f);
    const float side = std::hypot(off.x, off.z) / (r + help);
    if (!(std::hypot(side, off.y / (h + help)) <= 1)) return false;
    lineOff = std::max(side, 0.5f);  // cerca del centro da igual: gana el de enfrente
    return !best.obj || lineOff < bestOff || (lineOff == bestOff && t < bestT);
  };
  const auto take = [&](uint8_t* obj, bool enemy, V3 c, float radius) {
    bestOff = lineOff;
    bestT = Dot(c - eye, dir);
    bestPos = c;
    bestRadius = std::clamp(radius, 25.0f, 400.0f);
    best = {obj, enemy, true, bestT};
  };
  if (uint8_t* mgr = *g_gimMgr) {
    auto** b = Rd<uint8_t**>(mgr, kGimMgrBegin);
    auto** e = Rd<uint8_t**>(mgr, kGimMgrEnd);
    for (; b && b < e; ++b) {
      uint8_t* g = *b;
      if (!g) continue;
      const V3 c = Vec(reinterpret_cast<const float*>(g + kGimPos));
      const float r = Rd<float>(g, kGimRadius);
      if (crosses(c, r, Rd<float>(g, kGimHeight)) && Breakable(g)) take(g, false, c, r);
    }
  }
  if (uint8_t* mgr = g_enemyBrainVt ? *g_npcMgr : nullptr) {
    auto** b = Rd<uint8_t**>(mgr, kNpcEnemies);
    auto** e = Rd<uint8_t**>(mgr, kNpcEnemiesEnd);
    for (; b && b < e; ++b) {
      uint8_t* g = *b;
      if (!g || !EnemyBrain(g)) continue;
      const float r = Rd<float>(g, kEnemyRadius), h = Rd<float>(g, kEnemyHeight);
      const V3 c = Vec(ModelVec(Rd<uint8_t*>(g, kChrModel), 0x50)) + V3{0, h / 2, 0};
      if (crosses(c, r, h)) take(g, true, c, r);
    }
  }
  if (!best.obj) return {};
  const V3 from = eye + dir * skip;
  // Se ve si está libre el camino a donde apunta la mira o al objeto mismo.
  const auto blocked = [&](V3 at) {
    const V3 to = at - from;
    const float len = Len(to);
    const float wall = RayDistance(from, to * (1 / std::max(len, 1.0f)), len);
    return wall >= 0 && wall < len - bestRadius - 60;
  };
  if (blocked(bestPos) && blocked(eye + dir * bestT)) return {};
  if (best.enemy) best.reacts = Chases(best.obj);
  return best;
}

// ---------------------------------------------------------------------------
// Estado. Todo corre en el hilo del juego; el dibujo lee los atómicos.
// ---------------------------------------------------------------------------

Player g_who;           // a quién se le puso
float g_animTime = 0;   // dónde va la 1300
double g_shotAt = -1e9;  // ms
double g_lastNormal = -1e9, g_graceUntil = -1e9;
float g_weight = 0;  // 0 = cámara del juego, 1 = sobre el hombro
float g_focus = 600;
float g_kick = 0;

uint8_t* g_pending = nullptr;  // al que le falta llegar el tiro
bool g_pendingEnemy = false;
double g_pendingAt = 0;        // cuándo llega
int g_pendingTries = 0;
uint8_t* g_forcing = nullptr;  // el golpe se está prestando para este objeto
bool g_forcedHit = false;

std::atomic<bool> g_broken{false};
std::atomic<bool> g_block{false};      // el juego no ve teclado ni botones
std::atomic<bool> g_holdBlock{false};  // hasta soltar todo, al guardarlas
std::atomic<bool> g_deny{false};       // ni las palancas ni el ratón: el tiro se le regresó
std::atomic<double> g_frameAt{-1e9};   // último cuadro de la cámara del campo
std::atomic<float> g_drawWeight{0}, g_drawKick{0};
std::atomic<bool> g_drawLocked{false}, g_drawEnemy{false};
std::atomic<double> g_drawHitAt{-1e9};
std::atomic<bool> g_drawFall{false};
std::atomic<float> g_white{0};  // la pantalla en blanco, 0 a 1
std::atomic<double> g_whiteUntil{-1e9};

// Para dibujar la bala: la vista de este cuadro y el último tiro.
struct View {
  V3 eye, front, right, up;
  float focal = 1;  // a 720 de alto
};
struct Bullet {
  double at = -1e9;   // ms en que sale
  float flight = 60;  // ms que tarda en llegar
  V3 from, to;
  bool impact = false;
};
SRWLOCK g_drawLock = SRWLOCK_INIT;
View g_view;
Bullet g_bullet, g_bounce;  // la suya y la que se le regresa

// --- El tiro que se regresa ---

// Desde que jala el gatillo ya no hay botón que la salve: la bala va, vuelve, ella
// cae y ahí se queda hasta que la pantalla se va a blanco y el juego la da por vencida.
enum class Fall { None, Going, Coming, Down, Over, Marked };
struct FallState {
  Fall step = Fall::None;
  double next = 0;  // ms en que pasa lo siguiente
  float t = 0;      // segundos desde que le pegó
  bool moves = false, lying = false;
  float time = 0;  // dónde va su animación
  V3 eye, dir;     // la cámara del hombro, de donde sale la de la caída
  float focus = 600, yaw = 0, pitch = 0, reach = 0;
};
FallState g_fall;
constexpr float kWhiteAt = 3.8f, kWhiteFor = 1.2f;  // segundos desde que le pegó
bool Falling() { return g_fall.step != Fall::None; }

float Smooth(float k) {
  k = std::clamp(k, 0.0f, 1.0f);
  return k * k * (3 - 2 * k);
}

// --- Piernas e inclinación ---

struct Body {
  const uint8_t* model = nullptr;  // solo se compara
  pose::Mix mix;
  float time = 0;     // dónde va la 11
  float runTime = 0;  // dónde va la 21
  float run = 0;      // 0 = piernas de caminar, 1 = de correr
};
SRWLOCK g_bodyLock = SRWLOCK_INIT;
Body g_body;
pose::Mat g_chest{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};  // cuánto se movió su pecho
std::atomic<bool> g_poseBroken{false};
V3 g_moved;              // velocidad con que la lleva el juego, cm por segundo
double g_movedAt = -1e9;
float g_legsIn = 0, g_legYaw = 0, g_legTime = 0;
bool g_backward = false;
bool g_running = false;  // va con el botón de correr (lo decide HkWalk)
float g_runIn = 0, g_runTime = 0, g_runRate = 1;  // g_runRate: 1 = a la velocidad de correr del juego
int g_feet = 0;  // la animación que llevan las piernas, o 0 si está quieta

float MotionLength(const uint8_t* data) {
  const uint8_t* file = data ? Rd<uint8_t*>(data, 0x18) : nullptr;  // el .g1a
  const float len = file ? Rd<float>(file, 0x10) : 0;
  return len > 0.2f && len < 10 ? len : 0;
}

// Lo que se pega a las manos en la 1300, donde lo lleva ahora.
V3 OnHands(V3 v) {
  AcquireSRWLockShared(&g_bodyLock);
  const pose::Mat m = g_chest;
  ReleaseSRWLockShared(&g_bodyLock);
  const auto at = [&](int j) { return v.x * m.m[0][j] + v.y * m.m[1][j] + v.z * m.m[2][j] + m.m[3][j]; };
  return {at(0), at(1), at(2)};
}

BuildPose_t g_origPose = nullptr;

// El esqueleto que arma ese controlador: [modelo] y sus huesos.
uint8_t* PoseTarget(const uint8_t* mc) {
  const uint8_t* a = Rd<uint8_t*>(mc, kMcModel);
  if (!a) return nullptr;
  a += Rd<int>(Rd<uint8_t*>(a, 8), 4);
  uint8_t* t = Rd<uint8_t*>(a + 8 * static_cast<ptrdiff_t>(Rd<int>(a, 0x22C)), 0x18);
  return t && Rd<uint8_t*>(t, 0x10) ? t : nullptr;
}

void PoseBody(uint8_t* self, const uint8_t* mc, const Body& body) {
  uint8_t* target = PoseTarget(mc);
  if (!target) return g_origPose(self);
  const uint8_t* skel = Rd<uint8_t*>(Rd<uint8_t*>(Rd<uint8_t*>(target, 0x10), 0x40), 0x10);
  skel = Rd<uint8_t*>(skel, 8 * static_cast<size_t>(Rd<uint32_t>(target, 8)));
  const int count = Rd<uint16_t>(Rd<uint8_t*>(skel, 0), 0xA);
  const uint8_t* joints = Rd<uint8_t*>(skel, 8);
  auto* local = Rd<pose::Mat*>(target, 0x18);
  int parent[pose::kMaxBones];
  for (int i = 0; i < count && i < pose::kMaxBones; ++i) parent[i] = Rd<int>(joints + 0x30 * i, 0xC);
  if (!local || !pose::KnownSkeleton(parent, count)) {
    if (!g_poseBroken.exchange(true)) LOG("SuelleGun: esqueleto distinto (%d huesos); no camina ni se inclina", count);
    return g_origPose(self);
  }
  // Primero la de caminar, con una copia del controlador: el juego no se entera.
  pose::Mat walk[pose::kMaxBones];
  const bool legs = body.mix.legs > 0 && MotionData(mc, kWalk);
  if (legs) {
    alignas(16) uint8_t copy[kMcSize];
    std::memcpy(copy, mc, sizeof copy);
    Wr<int>(copy, kMcId, kWalk);
    Wr<float>(copy, kMcTime, body.time);
    Wr<int>(copy, kMcPrevId, 0xFFFF);  // sin mezcla con la anterior: esa no existe
    Wr<int>(copy, kMcPrevId + 4, 0x7FFF);
    Wr<uint64_t>(copy, kMcFace, 0);
    g_buildPose(copy);
    std::memcpy(walk, local, sizeof(pose::Mat) * static_cast<size_t>(count));
  }
  // Corriendo, las piernas van hacia las de la 21, armadas igual.
  if (legs && body.run > 0 && MotionData(mc, kRunLegs)) {
    alignas(16) uint8_t copy[kMcSize];
    std::memcpy(copy, mc, sizeof copy);
    Wr<int>(copy, kMcId, kRunLegs);
    Wr<float>(copy, kMcTime, body.runTime);
    Wr<int>(copy, kMcPrevId, 0xFFFF);
    Wr<int>(copy, kMcPrevId + 4, 0x7FFF);
    Wr<uint64_t>(copy, kMcFace, 0);
    g_buildPose(copy);
    pose::BlendAll(walk, local, count, body.run);
  }
  g_origPose(self);
  const pose::Mat chest = pose::Apply(local, legs ? walk : nullptr, parent, count, body.mix);
  AcquireSRWLockExclusive(&g_bodyLock);
  g_chest = chest;
  ReleaseSRWLockExclusive(&g_bodyLock);
}

void HkPose(uint8_t* self) {
  const uint8_t* mc = self - Rd<int>(self - 4, 0) + g_poseAdjust;
  AcquireSRWLockShared(&g_bodyLock);
  const Body body = g_body;
  ReleaseSRWLockShared(&g_bodyLock);
  if (!body.model || mc - kMc != body.model || g_poseBroken.load(std::memory_order_relaxed)) return g_origPose(self);
  __try {
    PoseBody(self, mc, body);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    g_poseBroken = true;
    LOG("SuelleGun: excepcion al armar la pose; ya no camina ni se inclina");
  }
}

bool CanWalk() { return g_modeVt && g_poseVt && g_walk.load() > 0 && !g_poseBroken.load(std::memory_order_relaxed); }

// Cada cuadro de la cámara: qué tanto caminan las piernas y hacia dónde.
void UpdateBody(const Player& p, bool out, float pitch, float dt) {
  const float speed = std::hypot(g_moved.x, g_moved.z);
  const bool moving = out && CanWalk() && speed > 10 && g_api->NowMs() - g_movedAt < 100;
  const bool running = moving && g_running;
  g_feet = running ? kRunLegs : moving ? kWalk : 0;
  const bool start = moving && g_legsIn <= 0;
  g_legsIn = std::clamp(g_legsIn + (moving ? dt : -dt) / 0.2f, 0.0f, 1.0f);
  g_runIn = std::clamp(g_runIn + (running ? dt : -dt) / 0.15f, 0.0f, 1.0f);

  if (moving) {
    // Solo hay animación hacia el frente: las piernas van hacia donde camina, o al
    // revés hacia el lado contrario. Apunta de lado, con el pecho a su izquierda, así
    // que a su derecha va de espaldas: de frente se torcía 145 grados de la cintura.
    constexpr float kSide = 28 * kPi / 180;
    const float to = WrapAngle(std::atan2(g_moved.x, g_moved.z) - PlayerYaw(p) - kSide);
    g_backward = std::fabs(to) > (g_backward && !start ? 82 : 98) * kPi / 180;
    const float want = kSide + (g_backward ? WrapAngle(to + kPi) : to);
    g_legYaw = start ? want : g_legYaw + (want - g_legYaw) * (1 - std::exp(-dt * 10));
    const float len = MotionLength(MotionData(p.model + kMc, kWalk));
    // 172 cm por segundo es el paso natural de la 11.
    const float step = dt * std::clamp(speed / 172, 0.4f, 2.0f);
    g_legTime = start ? 0.15f : g_legTime + (g_backward ? -step : step);
    if (len > 0) g_legTime -= len * std::floor(g_legTime / len);
    if (running) {
      // La 21 va a su paso cuando corre a la velocidad de correr del juego.
      const float runLen = MotionLength(MotionData(p.model + kMc, kRunLegs));
      const float runStep = dt * std::clamp(g_runRate, 0.5f, 1.5f);
      g_runTime = g_runIn <= dt / 0.15f + 1e-4f ? 0 : g_runTime + (g_backward ? -runStep : runStep);
      if (runLen > 0) g_runTime -= runLen * std::floor(g_runTime / runLen);
    }
  }
  Body b;
  b.model = p.model;
  const float run = g_runIn * g_runIn * (3 - 2 * g_runIn);
  b.mix = {g_legsIn * g_legsIn * (3 - 2 * g_legsIn), g_legYaw, pitch};
  b.time = g_legTime;
  b.runTime = g_runTime;
  b.run = run;
  AcquireSRWLockExclusive(&g_bodyLock);
  g_body = b;
  ReleaseSRWLockExclusive(&g_bodyLock);
  for (int i = 0; i < g_efCount; ++i)
    Put(reinterpret_cast<float*>(g_efs[i].ef + kEfPos), OnHands(g_efs[i].pos));
}

void ForgetBody() {
  g_legsIn = 0;
  g_runIn = 0;
  g_running = false;
  g_feet = 0;
  AcquireSRWLockExclusive(&g_bodyLock);
  g_body = {};
  ReleaseSRWLockExclusive(&g_bodyLock);
}

// --- Pisadas (FMPlayer, lugar 13) ---

// Cada cuadro, después de armar la pose, el juego ve qué animación trae: con la 11
// y la 21 suena un paso cada que el tiempo entra o sale de un tramo de ella, y con
// cualquier otra no suena nada. Apuntando trae la 1300, así que durante esa
// llamada se le prestan el número y el tiempo de las piernas.
using Feet_t = void (*)(uint8_t* chr, float dt);
Feet_t g_origFeet = nullptr;
constexpr size_t kVtFeet = 13, kMcStart = 0x10, kMcEnd = 0x14;  // de dónde a dónde va la animación
void HkFeet(uint8_t* chr, float dt) {
  if (g_gun == Gun::Away || chr != g_who.chr || Rd<uint8_t*>(chr, kChrModel) != g_who.model || MotionId(g_who) != kShot)
    return g_origFeet(chr, dt);
  uint8_t* mc = g_who.model + kMc;
  const float len = g_feet ? MotionLength(MotionData(mc, g_feet)) : 0;
  const uint16_t id = Rd<uint16_t>(mc, kMcId);
  const float time = Rd<float>(mc, kMcTime), start = Rd<float>(mc, kMcStart), end = Rd<float>(mc, kMcEnd);
  Wr<uint16_t>(mc, kMcId, static_cast<uint16_t>(len > 0 ? g_feet : 0));  // 0 = parada: empieza de nuevo
  Wr<float>(mc, kMcTime, g_feet == kRunLegs ? g_runTime : g_legTime);
  Wr<float>(mc, kMcStart, 0);
  Wr<float>(mc, kMcEnd, len);
  g_origFeet(chr, dt);
  Wr<uint16_t>(mc, kMcId, id);
  Wr<float>(mc, kMcTime, time);
  Wr<float>(mc, kMcStart, start);
  Wr<float>(mc, kMcEnd, end);
}

bool PlayAt(const Player& p, int id, float blend, float time) {
  g_play(p.model, id, -1, blend, false);
  if (time >= 0) Wr<float>(p.model, kMc + kMcTime, time);
  return MotionId(p) == id;
}

// La 1300. El juego arma la lista de efectos al ponerla y deja fuera los que estén
// apagados: se prenden solo para eso.
bool PlayShot(const Player& p, float blend, float time) {
  for (int i = 0; i < g_efCount; ++i) g_efs[i].ef[kEfActive] = g_efs[i].active;
  const bool ok = PlayAt(p, kShot, blend, time);
  GateFlash();
  return ok;
}

void Sound(int id) {
  if (!g_playSound || id < 0) return;
  SoundArgs a{};
  a.id = id;
  a.volume = 0.5f;
  a.slot = -1;
  a.pan = 64;
  g_playSound(&a);
}

// De donde está parada: x del modelo hacia su izquierda, z hacia el frente.
V3 ModelToWorld(const Player& p, V3 v) {
  const float yaw = PlayerYaw(p), c = std::cos(yaw), s = std::sin(yaw);
  return PlayerPos(p) + V3{v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}

void RestorePlayer(const Player& p) {
  __try {
    ResetObjects(p.model);
    Wr<float>(p.model, kMc + kMcSpeed, 1.0f);
    if (const int id = MotionId(p); id == kShot || id == kFalling || id == kLying) {
      PlayAt(p, 0, 0.2f, -1);  // parada: de ahí sigue el juego
      p.model[kMc + kMcLoop] = 1;
    }
    if (g_chrMotion) Wr<int>(p.chr, g_chrMotion, -1);  // que el juego vuelva a poner la que toque
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    LOG("SuelleGun: excepcion al guardar las pistolas");
  }
}

// `lost`: el juego ya empezó su derrota. La suya también es en blanco, y sale en este mismo cuadro.
void PutAway(const char* why, bool lost = false) {
  if (g_gun == Gun::Away) return;
  g_gun = Gun::Away;
  g_pending = nullptr;
  g_block = false;
  g_holdBlock = true;
  RestoreFlash();
  // Si cambió de personaje o de modelo, el de antes ya no es de nadie.
  const Player now = Suelle();
  if (now.model && now.model == g_who.model && now.chr == g_who.chr) RestorePlayer(now);
  g_who = {};
  if (Falling()) {
    if (g_fall.step == Fall::Marked && !lost) grave::TakeBack();
    if (g_fall.step >= Fall::Down) g_weight = 0;  // la cámara del juego, de una vez
    g_fall = {};
    g_deny = false;
    g_white = lost ? 1.0f : 0.0f;
    g_whiteUntil = g_api->NowMs() + 250;
  }
  LOG("SuelleGun: guardadas (%s)", why);
}

bool CanDraw(const Player& p) {
  if (!p.model || g_api->NowMs() - g_lastNormal > 100) return false;
  uint8_t* brain = Brain(p);
  if (!brain || Rd<int>(brain, g_brainAttacking) != 0) return false;
  // Parada, caminando, corriendo o la espera larga. Nada de saltos, escoba...
  const int id = MotionId(p);
  return id <= 22 || (id >= 60 && id < 70);
}

void DrawGuns(const Player& p) {
  // Que la de caminar ya esté cargada.
  if (CanWalk() && !MotionData(p.model + kMc, kWalk)) {
    PlayAt(p, kWalk, 0, 0);
    if (!MotionData(p.model + kMc, kWalk)) LOG("SuelleGun: no cargo la animacion %d; caminara sin mover las piernas", kWalk);
  }
  // La de correr casi siempre ya está (el juego la usa). Si no, se carga sin
  // sus efectos, que se regresan al salir de aquí.
  const bool loadRun = CanWalk() && g_brainDash && !MotionData(p.model + kMc, kRunLegs);
  MutedEffects mute(loadRun ? ActionOf(p.model, kRunLegs) : nullptr);
  if (loadRun) {
    PlayAt(p, kRunLegs, 0, 0);
    if (!MotionData(p.model + kMc, kRunLegs)) LOG("SuelleGun: no cargo la animacion %d; corriendo camina", kRunLegs);
  }
  SnapshotObjects(p.model);
  ApplyFlash(p.model);
  if (!PlayShot(p, 0.15f, 0)) {
    RestoreFlash();
    LOG("SuelleGun: el modelo no tomo la animacion %d (quedo en %d)", kShot, MotionId(p));
    ResetObjects(p.model);
    return;
  }
  g_who = p;
  g_gun = Gun::Draw;
  g_animTime = 0;
  g_second = false;
  g_pending = nullptr;
  g_shotAt = -1e9;
  g_block = true;
  LOG("SuelleGun: afuera");
}

// La 1300, cada cuadro: corre hasta donde toca y ahí se queda.
void Animate(const Player& p) {
  if (MotionId(p) != kShot) PlayShot(p, 0, g_animTime);  // el juego puso otra: sigue donde iba
  float t = Rd<float>(p.model, kMc + kMcTime);
  const float holdA = g_holdA / 60.0f, holdB = g_holdB / 60.0f, last = g_lastFrame / 60.0f;
  float speed = 0;
  if (g_gun == Gun::Draw) {
    speed = 1.3f;
    if (t >= holdA) g_gun = Gun::Ready;
  } else if (g_gun == Gun::Shot) {
    speed = 1;
    if (!g_second && t >= holdB) {
      g_second = true;
      g_gun = Gun::Ready;
    } else if (g_second && t >= last) {
      PlayShot(p, 0.12f, holdA);
      g_second = false;
      g_gun = Gun::Ready;
    }
  }
  if (g_gun == Gun::Ready) {
    speed = 0;
    t = g_second ? holdB : holdA;
    Wr<float>(p.model, kMc + kMcTime, t);
    if (!g_gunsLooked) {
      g_gunsLooked = true;
      FindGuns(p.model);
      LOG("SuelleGun: %d modelos de pistola a la vista", g_gunCount);
    }
  }
  g_animTime = t;
  Wr<float>(p.model, kMc + kMcSpeed, speed);
  p.model[kMc + kMcLoop] = 0;
  p.model[kMc + kMcEnded] = 0;
  GateFlash();
  KeepGuns(p.model);
}

// ---------------------------------------------------------------------------
// El golpe prestado
// ---------------------------------------------------------------------------

using WandCheck_t = bool (*)(uint8_t* self, int* out);
using InRange_t = bool (*)(uint8_t* g, const float* pos, float radius, uintptr_t flag);
using Damage_t = void (*)(uint8_t* g, int n);
WandCheck_t g_origWandCheck = nullptr;

struct PatchedGimmick {
  void** vt;
  InRange_t inRange;
  Damage_t damage;
};
PatchedGimmick g_patched[8];
int g_patchedCount = 0;

const PatchedGimmick* PatchOf(void** vt) {
  for (int i = 0; i < g_patchedCount; ++i)
    if (g_patched[i].vt == vt) return &g_patched[i];
  return nullptr;
}

bool HkInRange(uint8_t* g, const float* pos, float radius, uintptr_t flag) {
  if (g == g_forcing) return true;
  return PatchOf(Rd<void**>(g, 0))->inRange(g, pos, radius, flag);
}
void HkDamage(uint8_t* g, int n) {
  PatchOf(Rd<void**>(g, 0))->damage(g, g == g_forcing ? g_damage.load() : n);
}

using Distance_t = float (*)(uint8_t* g, const float* pos);
Distance_t g_origDistance = nullptr;
float HkDistance(uint8_t* g, const float* pos) {
  if (g == g_forcing) return 0;
  return g_gun != Gun::Away ? FLT_MAX : g_origDistance(g, pos);
}

using CanTalk_t = bool (*)(uint8_t* brain);
CanTalk_t g_origCanTalk = nullptr;
thread_local bool tl_inNormal = false;
bool HkCanTalk(uint8_t* brain) { return !(tl_inNormal && g_gun != Gun::Away) && g_origCanTalk(brain); }

bool SetSlot(void** slot, void* value) {
  DWORD old;
  if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
  *slot = value;
  VirtualProtect(slot, sizeof(void*), old, &old);
  return true;
}

// Las clases de objetos que hay en este mapa, para que no salga su globo. Todas
// traen la misma función; la que no, se deja como está.
void QuietGimmicks() {
  uint8_t* mgr = g_origDistance ? *g_gimMgr : nullptr;
  if (!mgr) return;
  auto** b = Rd<uint8_t**>(mgr, kGimMgrBegin);
  auto** e = Rd<uint8_t**>(mgr, kGimMgrEnd);
  for (; b && b < e; ++b) {
    void** vt = *b ? Rd<void**>(*b, 0) : nullptr;
    if (vt && vt[kVtGimDistance] == reinterpret_cast<void*>(g_origDistance))
      SetSlot(vt + kVtGimDistance, reinterpret_cast<void*>(&HkDistance));
  }
}

// La primera vez que se le dispara a cada clase de objeto.
bool PatchGimmick(uint8_t* g) {
  auto** vt = Rd<void**>(g, 0);
  if (PatchOf(vt)) return true;
  if (g_patchedCount == 8) return false;
  g_patched[g_patchedCount++] = {vt, reinterpret_cast<InRange_t>(vt[kVtGimInRange]),
                                 reinterpret_cast<Damage_t>(vt[kVtGimDamage])};
  return SetSlot(vt + kVtGimInRange, reinterpret_cast<void*>(&HkInRange)) &&
         SetSlot(vt + kVtGimDamage, reinterpret_cast<void*>(&HkDamage));
}

// "Ya se le puede pegar": a las rocas hay que verlas de frente, y en los barriles
// hay que estar parada en su zona de 4 x 4 metros. Para el tiro no hace falta.
using WandReady_t = bool (*)(uint8_t* self);
WandReady_t g_origWandReady = nullptr;
bool HkWandReady(uint8_t* self) {
  const auto* g = Rd<const uint8_t*>(self, kBehaviorOwner);
  return (g && (g == tl_asking || g == g_forcing)) || g_origWandReady(self);
}

bool HkWandCheck(uint8_t* self, int* out) {
  if (!g_forcing || Rd<uint8_t*>(self, kBehaviorOwner) != g_forcing) return g_origWandCheck(self, out);
  const Player p = Suelle();
  uint8_t* brain = p.model ? Brain(p) : nullptr;
  if (!brain) return g_origWandCheck(self, out);
  const int attacking = Rd<int>(brain, g_brainAttacking), attack = Rd<int>(brain, g_brainAttack);
  const float time = Rd<float>(brain, g_brainTime);
  const uint8_t finish = p.chr[g_playerFinish];
  Wr<int>(brain, g_brainAttacking, 1);
  Wr<int>(brain, g_brainAttack, kAttackFinish);
  Wr<float>(brain, g_brainTime, kFinishHit);
  const bool r = g_origWandCheck(self, out);
  Wr<int>(brain, g_brainAttacking, attacking);
  Wr<int>(brain, g_brainAttack, attack);
  Wr<float>(brain, g_brainTime, time);
  p.chr[g_playerFinish] = finish;
  if (r) g_forcedHit = true;
  return r;
}

// La bala llegó a un enemigo: si es débil, cae; si no y sabe perseguir, va por
// ella. True si cayó: el juego ya pasó a otro estado.
bool HitEnemy(uint8_t* enemy) {
  uint8_t* brain = EnemyExists(enemy) ? EnemyBrain(enemy) : nullptr;
  if (!brain) return false;
  const bool chases = Chases(enemy);
  if (chases && defeat::Weak(enemy, g_weak.load()) && defeat::Start(enemy)) {
    g_drawHitAt = g_lastNormal;  // el sonido lo pone el golpe del juego
    return true;
  }
  if (chases) {
    Provoke(brain);
    AngryIcon(enemy);
  }
  Sound(g_hitSound);
  g_drawHitAt = g_lastNormal;
  LOG("SuelleGun: le pego a un enemigo (guion %.40s): %s", EnemyScript(enemy), chases ? "la persigue" : "no se mueve");
  return false;
}

// --- FMStateNormal::Update ---

using StateUpdate_t = uintptr_t (*)(void*, float);
StateUpdate_t g_origNormal = nullptr;

uintptr_t CallNormal(void* self, float dt) {
  tl_inNormal = true;
  const uintptr_t r = g_origNormal(self, dt);
  tl_inNormal = false;
  return r;
}

uintptr_t HkNormal(void* self, float dt) {
  g_lastNormal = g_api->NowMs();
  notice::Update(g_weight > 0);
  if (defeat::Deliver()) {
    g_graceUntil = g_lastNormal + 1500;
    return 0;
  }
  if (g_fall.step == Fall::Over) {  // el lugar 4 de este estado, en este mismo cuadro, la recoge
    grave::Defeat();
    g_fall.step = Fall::Marked;
    g_fall.next = g_lastNormal + 2000;
  }
  if (g_gun != Gun::Away) QuietGimmicks();
  uint8_t* target = g_pending;
  if (!target || g_lastNormal < g_pendingAt) return CallNormal(self, dt);
  if (g_pendingEnemy) {
    g_pending = nullptr;
    return g_gun != Gun::Away && HitEnemy(target) ? 0 : CallNormal(self, dt);
  }
  if (g_gun == Gun::Away || !GimmickExists(target) || !Breakable(target) || !PatchGimmick(target)) {
    g_pending = nullptr;
    return CallNormal(self, dt);
  }
  const int before = GimmickHp(target);
  Wr<uint8_t*>(*g_gimMgr, kGimMgrCurrent, target);
  g_forcedHit = false;
  g_forcing = target;
  const uintptr_t r = CallNormal(self, dt);
  g_forcing = nullptr;
  // Para pegarle tuvo que ser "el más cercano", y con eso el juego puso su globo.
  if (g_dropButton)
    if (uint8_t* hud = g_hud()) g_dropButton(hud, true);
  if (g_forcedHit) {
    g_pending = nullptr;
    g_graceUntil = g_lastNormal + 1500;  // el juego pasa por la reacción del objeto
    g_drawHitAt = g_lastNormal;
    LOG("SuelleGun: le pego a un objeto (vida %d -> %d)", before, GimmickExists(target) ? GimmickHp(target) : 0);
  } else if (++g_pendingTries >= 5) {
    g_pending = nullptr;
    LOG("SuelleGun: el juego no reviso el golpe en 5 cuadros; el tiro se pierde");
  }
  return r;
}

// --- La espera después del golpe ---

using WaitDone_t = bool (*)(uint8_t* self);
WaitDone_t g_origWaitDone = nullptr;
bool HkWaitDone(uint8_t* self) {
  const Player p = g_gun != Gun::Away ? Suelle() : Player{};
  uint8_t* brain = p.model ? Brain(p) : nullptr;
  if (!brain) return g_origWaitDone(self);
  const int attacking = Rd<int>(brain, g_brainAttacking);
  Wr<int>(brain, g_brainAttacking, 1);
  const bool r = g_origWaitDone(self);
  Wr<int>(brain, g_brainAttacking, attacking);
  return r;
}

// --- FMBrainUser::UserModeNormal::Update: la mueve ---

using ModeUpdate_t = bool (*)(void* self, uint8_t* brain, float dt, float cameraYaw);
ModeUpdate_t g_origMode = nullptr;
bool HkWalk(void* self, uint8_t* brain, float dt, float cameraYaw) {
  const Player p = g_gun != Gun::Away ? Suelle() : Player{};
  if (!p.model || p.model != g_who.model || brain != Brain(p) || Rd<int>(brain, g_brainAttacking) != 0)
    return g_origMode(self, brain, dt, cameraYaw);
  uint8_t* mc = p.model + kMc;
  const float speed = Rd<float>(brain, g_brainSpeed), rate = Rd<float>(mc, kMcSpeed), yaw = PlayerYaw(p);
  const uint8_t loop = mc[kMcLoop];
  const int play = Rd<int>(p.model, g_playOff);
  // Con el botón de correr (lo que dejó el cuadro anterior) va a la velocidad de
  // correr del juego; si no, camina despacio. Las dos viendo a la mira.
  g_running = !Falling() && g_brainDash && brain[g_brainDash] && MotionData(mc, kRunLegs);
  if (g_running) g_runRate = speed > 1 ? std::hypot(g_moved.x, g_moved.z) / (speed * 1.5f) : 1;
  if (!g_running) Wr<float>(brain, g_brainSpeed, Falling() ? 1.0f : static_cast<float>(g_walk.load()));
  Wr<int>(p.model, g_playOff, -1);
  const bool r = g_origMode(self, brain, dt, cameraYaw);
  Wr<int>(p.model, g_playOff, play);
  Wr<float>(brain, g_brainSpeed, speed);
  Wr<float>(mc, kMcSpeed, rate);
  mc[kMcLoop] = loop;
  // Ella sigue viendo a la mira, no a donde va. Siempre: el giro del juego se
  // queda en el cerebro y llega al modelo después, aquí todavía no se nota.
  reinterpret_cast<SetYaw_t>(Rd<void**>(p.chr, 0)[kVtSetYaw])(p.chr, yaw);
  if (dt > 1e-4f) {
    g_moved = Vec(reinterpret_cast<const float*>(brain + kBrainMove)) * (1 / dt);
    g_movedAt = g_api->NowMs();
  }
  return r;
}

// --- Estados que la sacan del campo: las guarda antes de que empiecen ---

// Un evento puede usar otra cámara, y entonces Frame no corre para guardarlas.
constexpr const char* kLeaving[] = {
    ".?AVFMStateEvent@@",   ".?AVFMStateSimpleEvent@@",    ".?AVFMStateTalk@@",           ".?AVFMStateEncount@@",
    ".?AVFMStateMenuMain@@", ".?AVFMStateChangeFieldMap@@", ".?AVFMStateChangeWorldMap@@", ".?AVFMStatePhotoMode@@",
    ".?AVFMStateAnnihilation@@",
};
using StateEnter_t = uintptr_t (*)(void*, void*, void*, void*);
StateEnter_t g_origEnter[std::size(kLeaving)] = {};

template <size_t N>
uintptr_t HkEnter(void* a, void* b, void* c, void* d) {
  if (defeat::Starting()) {  // no es batalla: siguen afuera
    leap::Forget();
    return g_origEnter[N](a, b, c, d);
  }
  const bool lost = std::strstr(kLeaving[N], "Annihilation");  // la derrota la lleva al taller
  PutAway(kLeaving[N] + 4, lost);
  if (lost || std::strstr(kLeaving[N], "Encount") || std::strstr(kLeaving[N], "ChangeFieldMap")) {
    ForgetProvoked();
    leap::Forget();
  }
  return g_origEnter[N](a, b, c, d);
}

void** FindVtable(const char* mangled, uint32_t offset = 0);

template <size_t... N>
int HookEnters(std::index_sequence<N...>) {
  int ok = 0;
  (
      [&] {
        void** vt = FindVtable(kLeaving[N]);
        if (!vt) return;
        g_origEnter[N] = reinterpret_cast<StateEnter_t>(vt[1]);
        ok += SetSlot(vt + 1, reinterpret_cast<void*>(&HkEnter<N>)) ? 1 : 0;
      }(),
      ...);
  return ok;
}

// ---------------------------------------------------------------------------
// Entrada
// ---------------------------------------------------------------------------

using XInputGetState_t = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
XInputGetState_t oXInputGetState = nullptr, oXInputGetStateEx = nullptr;
using GetDeviceState_t = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPVOID);
using GetDeviceData_t = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD,
                                                    DWORD);
GetDeviceState_t oGetDeviceState = nullptr;
GetDeviceData_t oGetDeviceData = nullptr;
std::atomic<void*> g_keyboardDev{nullptr};
thread_local bool tl_ownRead = false;

// El botón de correr del juego sí pasa. UserModeNormal pregunta por el botón 7
// del juego y por la tecla 0x63 de su tabla; las dos se leen de donde el juego
// las tiene, por si las cambiaron en las opciones.
constexpr int kRunButton = 7, kRunKey = 0x63, kKeySize = 40, kKeyDik = 0x20, kXInputCount = 14;
const uint8_t* g_keyMap = nullptr;     // teclas del juego (0x6A de 40 bytes)
const uint8_t* g_padMap = nullptr;     // botón del juego -> botón del mando (int)
const uint8_t* g_xinputMap = nullptr;  // botón del mando <- máscara de XInput: {int, uint16}

int RunKey() {
  if (!g_keyMap) return 0;
  const int k = Rd<int>(g_keyMap, kRunKey * kKeySize + kKeyDik);
  return k > 0 && k < 256 ? k : 0;
}

void KeepRun(const XINPUT_GAMEPAD& was, XINPUT_GAMEPAD& to) {
  if (!g_padMap || !g_xinputMap) return;
  const int pad = Rd<int>(g_padMap, kRunButton * 4);
  if (pad == 6) to.bLeftTrigger = was.bLeftTrigger;  // los gatillos van aparte
  if (pad == 7) to.bRightTrigger = was.bRightTrigger;
  for (int i = 0; i < kXInputCount; ++i)
    if (Rd<int>(g_xinputMap, i * 8) == pad) to.wButtons |= was.wButtons & Rd<uint16_t>(g_xinputMap, i * 8 + 4);
}

// Solo mientras la cámara del campo siga corriendo: si el juego pasa a otra
// cosa, nunca se queda sin controles.
bool Blocking() {
  return (g_block.load(std::memory_order_relaxed) || g_holdBlock.load(std::memory_order_relaxed)) &&
         !g_broken.load(std::memory_order_relaxed) && g_api->NowMs() - g_frameAt.load() < 400 && !MenuOpen();
}

// Quedan las palancas: con una camina y con la otra apunta. Y el de correr.
void FilterPad(DWORD r, XINPUT_STATE* s) {
  if (tl_ownRead || r != ERROR_SUCCESS || !s || !Blocking()) return;
  const XINPUT_GAMEPAD was = s->Gamepad;
  ZeroMemory(&s->Gamepad, sizeof s->Gamepad);
  if (g_deny.load(std::memory_order_relaxed)) return;
  s->Gamepad.sThumbRX = was.sThumbRX;
  s->Gamepad.sThumbRY = was.sThumbRY;
  if (!CanWalk()) return;
  s->Gamepad.sThumbLX = was.sThumbLX;
  s->Gamepad.sThumbLY = was.sThumbLY;
  KeepRun(was, s->Gamepad);
}
DWORD WINAPI HkXInputGetState(DWORD i, XINPUT_STATE* s) {
  const DWORD r = oXInputGetState(i, s);
  FilterPad(r, s);
  return r;
}
DWORD WINAPI HkXInputGetStateEx(DWORD i, XINPUT_STATE* s) {
  const DWORD r = oXInputGetStateEx(i, s);
  FilterPad(r, s);
  return r;
}

HRESULT STDMETHODCALLTYPE HkGetDeviceState(IDirectInputDevice8A* self, DWORD cb, LPVOID data) {
  const HRESULT hr = oGetDeviceState(self, cb, data);
  if (cb == 256) g_keyboardDev.store(self, std::memory_order_relaxed);
  if (FAILED(hr) || !data || !Blocking()) return hr;
  if (g_deny.load(std::memory_order_relaxed)) {
    if (cb == 256 || cb == sizeof(DIMOUSESTATE) || cb == sizeof(DIMOUSESTATE2)) std::memset(data, 0, cb);
    return hr;
  }
  if (cb == 256) {
    auto* keys = static_cast<uint8_t*>(data);
    constexpr uint8_t kMove[] = {DIK_W, DIK_A, DIK_S, DIK_D};
    uint8_t held[std::size(kMove)] = {};
    const int run = CanWalk() ? RunKey() : 0;
    const uint8_t runHeld = run ? keys[run] : 0;
    if (CanWalk())
      for (size_t i = 0; i < std::size(kMove); ++i) held[i] = keys[kMove[i]];
    std::memset(keys, 0, cb);
    for (size_t i = 0; i < std::size(kMove); ++i) keys[kMove[i]] = held[i];
    if (run) keys[run] = runHeld;
  } else if (cb == sizeof(DIMOUSESTATE) || cb == sizeof(DIMOUSESTATE2)) {
    auto* m = static_cast<uint8_t*>(data);  // el movimiento se queda: con él se apunta
    std::memset(m + offsetof(DIMOUSESTATE, lZ), 0, cb - offsetof(DIMOUSESTATE, lZ));
  }
  return hr;
}
HRESULT STDMETHODCALLTYPE HkGetDeviceData(IDirectInputDevice8A* self, DWORD cb, LPDIDEVICEOBJECTDATA data,
                                          LPDWORD inOut, DWORD flags) {
  const HRESULT hr = oGetDeviceData(self, cb, data, inOut, flags);
  if (SUCCEEDED(hr) && inOut && !(flags & DIGDD_PEEK) && self == g_keyboardDev.load(std::memory_order_relaxed) &&
      Blocking())
    *inOut = 0;
  return hr;
}

bool Hook(void* target, void* detour, void** orig, const char* what) {
  if (!target) return false;
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) LOG("SuelleGun: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
  return st == MH_OK;
}

DWORD WINAPI InstallInput(LPVOID) {
  if (HMODULE x = LoadLibraryW(L"xinput1_3.dll")) {
    Hook(reinterpret_cast<void*>(GetProcAddress(x, "XInputGetState")), reinterpret_cast<void*>(&HkXInputGetState),
         reinterpret_cast<void**>(&oXInputGetState), "XInputGetState");
    Hook(reinterpret_cast<void*>(GetProcAddress(x, MAKEINTRESOURCEA(100))),
         reinterpret_cast<void*>(&HkXInputGetStateEx), reinterpret_cast<void**>(&oXInputGetStateEx),
         "XInputGetStateEx");
  }
  wchar_t sys[MAX_PATH];
  GetSystemDirectoryW(sys, MAX_PATH);
  HMODULE dinput = LoadLibraryW((std::wstring(sys) + L"\\dinput8.dll").c_str());
  auto create = dinput ? reinterpret_cast<decltype(&DirectInput8Create)>(GetProcAddress(dinput, "DirectInput8Create"))
                       : nullptr;
  IDirectInput8A* di = nullptr;
  if (create && SUCCEEDED(create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8A,
                                 reinterpret_cast<void**>(&di), nullptr)) &&
      di) {
    IDirectInputDevice8A* kb = nullptr;
    if (SUCCEEDED(di->CreateDevice(GUID_SysKeyboard, &kb, nullptr)) && kb) {
      void** vt = *reinterpret_cast<void***>(kb);
      Hook(vt[9], reinterpret_cast<void*>(&HkGetDeviceState), reinterpret_cast<void**>(&oGetDeviceState),
           "IDirectInputDevice8A::GetDeviceState");
      Hook(vt[10], reinterpret_cast<void*>(&HkGetDeviceData), reinterpret_cast<void**>(&oGetDeviceData),
           "IDirectInputDevice8A::GetDeviceData");
      kb->Release();
    }
    di->Release();
  }
  LOG("SuelleGun: entrada lista (XInput %s, DirectInput %s)", oXInputGetState ? "si" : "no",
      oGetDeviceState ? "si" : "no");
  return 0;
}

// Mando sin filtrar (el primero conectado). Preguntar por uno que no está es
// lento: si no hay, se vuelve a ver cada tres segundos y nada más uno.
bool ReadPad(XINPUT_STATE* s) {
  static DWORD index = 0;
  static double nextTry = 0;
  const double now = g_api->NowMs();
  if (!oXInputGetState || now < nextTry) return false;
  tl_ownRead = true;
  const bool ok = oXInputGetState(index, s) == ERROR_SUCCESS;
  tl_ownRead = false;
  if (ok) return true;
  index = (index + 1) % 4;
  nextTry = now + (index ? 250 : 3000);
  return false;
}

struct Buttons {
  bool toggle = false, shoot = false, cancel = false, any = false;
};
Buttons ReadButtons() {
  Buttons b;
  DWORD pid = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &pid);
  if (pid != GetCurrentProcessId() || MenuOpen()) return b;
  const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
  const int key = g_key.load();
  const bool kt = key && down(key), ks = down(VK_LBUTTON), kc = down(VK_ESCAPE) || down(VK_BACK);
  bool pt = false, ps = false, pc = false, pany = false;
  XINPUT_STATE s{};
  if (ReadPad(&s)) {
    const XINPUT_GAMEPAD& g = s.Gamepad;
    pt = g_padButton.load() && (g.wButtons & XINPUT_GAMEPAD_DPAD_DOWN);
    ps = g.bRightTrigger > 100;
    pc = (g.wButtons & XINPUT_GAMEPAD_B) != 0;
    pany = g.wButtons != 0 || g.bRightTrigger > 30 || g.bLeftTrigger > 30;
  }
  b.toggle = kt || pt;
  b.shoot = ks || ps;
  b.cancel = kc || pc;
  b.any = kt || ks || kc || pany;
  return b;
}

// ---------------------------------------------------------------------------
// Cada cuadro, después de la cámara del campo
// ---------------------------------------------------------------------------

using CamUpdate_t = uintptr_t (*)(uint8_t* self, float dt, uint8_t* cam);
CamUpdate_t g_origCam = nullptr;
bool g_camMine = false;          // lo que trae la cámara lo puso el plugin
float g_gameView[8], g_gameFov;  // lo que había calculado el juego

void TurnPlayer(const Player& p, float want, float dt) {
  const float yaw = PlayerYaw(p);
  const float turn = std::clamp(WrapAngle(want - yaw), -20 * dt, 20 * dt);  // media vuelta en 0.16 s
  if (std::fabs(turn) < 1e-4f) return;
  reinterpret_cast<SetYaw_t>(Rd<void**>(p.chr, 0)[kVtSetYaw])(p.chr, WrapAngle(yaw + turn));
}

// Tiro: suena siempre; si la mira está en algo, ese recibe el golpe cuando la
// bala llega. `skip`: a qué distancia del ojo está ella.
void Shoot(const Player& p, const Target& target, V3 eye, V3 dir, float skip) {
  g_gun = Gun::Shot;
  g_shotAt = g_api->NowMs();
  g_kick = 1;
  Sound(g_shotSound);
  const V3 from = eye + dir * skip;
  const float range = g_range.load() * 100.0f, reach = target.obj ? target.dist - skip : range;
  // En el cementerio se sabe en qué piedra pega, y si es de las que regresan el tiro.
  const grave::Shot stone = grave::Judge(g_graves.load(), PlayerPos(p), from, dir, reach);
  Bullet b;
  b.impact = target.obj || stone.hit;
  float dist = stone.judged && (stone.deadly || !target.obj) ? stone.dist : reach;
  if (!stone.judged && !target.obj)
    if (const float wall = RayDistance(from, dir, range); wall >= 0) b.impact = true, dist = wall;
  b.from = ModelToWorld(p, OnHands(g_muzzle[g_second]));
  b.to = from + dir * dist;
  b.at = g_shotAt + 2000.0 / 60;  // la pose dispara dos cuadros después
  b.flight = std::clamp(Len(b.to - b.from) / 30, 50.0f, 110.0f);
  g_pending = stone.deadly ? nullptr : target.obj;
  g_pendingEnemy = target.enemy;
  g_pendingAt = b.at + b.flight;
  g_pendingTries = 0;
  AcquireSRWLockExclusive(&g_drawLock);
  g_bullet = b;
  ReleaseSRWLockExclusive(&g_drawLock);
  if (!stone.deadly) return;
  g_fall = {};
  g_fall.step = Fall::Going;
  g_fall.next = b.at + b.flight;
  g_deny = true;
  LOG("SuelleGun: tiro en el cementerio (%.0f, %.0f, %.0f): se le regresa", b.to.x, b.to.y, b.to.z);
}

void PublishView(const uint8_t* cam) {
  View v;
  v.eye = Vec(reinterpret_cast<const float*>(cam + kCamEye));
  v.front = Vec(reinterpret_cast<const float*>(cam + kCamTarget)) - v.eye;
  v.front = v.front * (1 / std::max(Len(v.front), 1.0f));
  const float flat = std::max(std::hypot(v.front.x, v.front.z), 1e-3f);
  v.right = {-v.front.z / flat, 0, v.front.x / flat};
  v.up = {-v.front.y * v.front.x / flat, flat, -v.front.y * v.front.z / flat};
  v.focal = 360 / std::tan(std::clamp(Rd<float>(cam, kCamFov), 0.05f, 3.0f) / 2);
  AcquireSRWLockExclusive(&g_drawLock);
  g_view = v;
  ReleaseSRWLockExclusive(&g_drawLock);
}

// Sacarlas, guardarlas solas si algo cambió, o con el botón.
void UpdateDrawn(const Player& p, bool toggle, bool cancel, double now) {
  if (g_gun == Gun::Away) {
    if (toggle && g_enabled.load() && CanDraw(p)) DrawGuns(p);
  } else if (!g_enabled.load()) {
    PutAway("plugin apagado");
  } else if (!p.model || p.model != g_who.model || p.chr != g_who.chr) {
    PutAway("cambio de personaje");
  } else if (now - g_lastNormal > 300 && now > g_graceUntil && !defeat::Active(now)) {
    PutAway("el campo cambio de estado");
  } else if (toggle || cancel) {
    PutAway("boton");
  }
}

// Cae y se queda tirada. Si el juego pone otra animación, se le vuelve a poner esa.
void AnimateFall(const Player& p) {
  FallState& f = g_fall;
  if (!f.moves) return;
  const int id = f.lying ? kLying : kFalling;
  if (MotionId(p) != id) PlayAt(p, id, 0, f.time);
  f.time = Rd<float>(p.model, kMc + kMcTime);
  const float len = MotionLength(MotionData(p.model + kMc, kFalling));
  if (!f.lying && f.time >= (len > 0 ? len : 1) - 0.02f) {
    f.lying = true;
    f.time = 0;
    f.moves = PlayAt(p, kLying, 0, 0);
  }
  Wr<float>(p.model, kMc + kMcSpeed, f.lying ? 0.2f : 1.0f);  // como en la derrota de batalla
  p.model[kMc + kMcLoop] = f.lying;
  p.model[kMc + kMcEnded] = 0;
  KeepGuns(p.model);
}

// Lo que sigue, cada cuadro. Si algo lo corta (cambian de personaje, empieza un
// evento), se guardan las pistolas y no pasó nada.
void StepFall(const Player& p, float dt, double now) {
  FallState& f = g_fall;
  if (!p.model || p.model != g_who.model || p.chr != g_who.chr) return PutAway("cambio de personaje");
  if (f.step != Fall::Marked && now - g_lastNormal > 1000) return PutAway("el campo cambio de estado");
  if (f.step == Fall::Going && now >= f.next) {
    if (g_bullet.impact) Sound(g_stoneSound);
    Bullet b;
    b.at = now + (g_bullet.impact ? 0 : 700);  // la que se fue al cielo tarda en volver
    b.from = g_bullet.to;
    b.to = ModelToWorld(p, {0, 100, 10});
    b.flight = std::clamp(Len(b.to - b.from) / 15, 120.0f, 260.0f);
    b.impact = true;
    AcquireSRWLockExclusive(&g_drawLock);
    g_bounce = b;
    ReleaseSRWLockExclusive(&g_drawLock);
    f.next = b.at + b.flight;
    f.step = Fall::Coming;
  } else if (f.step == Fall::Coming && now >= f.next) {
    Sound(g_hurtSound);
    grave::Cry();
    g_gun = Gun::Ready;
    f.yaw = PlayerYaw(p);
    f.reach = FLT_MAX;
    f.next = now + 15000;  // por si el tiempo del juego se detiene: no la deja ahí para siempre
    f.moves = PlayAt(p, kFalling, 0.06f, 0);
    if (!f.moves) LOG("SuelleGun: no cargo la animacion %d; pierde de pie", kFalling);
    f.step = Fall::Down;
  } else if (f.step == Fall::Down) {
    f.t = now > f.next ? kWhiteAt + kWhiteFor : f.t + dt;
    if (f.t >= kWhiteAt + kWhiteFor) f.step = Fall::Over;
  } else if (f.step == Fall::Marked && grave::Taken()) {
    return PutAway("derrota", true);
  } else if (f.step == Fall::Marked && now > f.next) {
    return PutAway("el juego no recogio la derrota");
  }
  if (f.step >= Fall::Down) AnimateFall(p);
}

// Del hombro sube despacio hasta verla tirada desde arriba, dando la vuelta.
void FallCamera(const Player& p, uint8_t* cam, float dt) {
  FallState& f = g_fall;
  const V3 body = ModelToWorld(p, {3, 15, -15});
  const float up = 250 + 45 * f.t, back = 0.38f * up, yaw = f.yaw + 0.11f * f.t;
  const V3 want = Lerp(f.eye, body + V3{-back * std::sin(yaw), up, -back * std::cos(yaw)}, Smooth(f.t / 1.7f));
  // Que no quede del otro lado de una lápida: se acerca de golpe y se aleja despacio.
  const V3 from = body + V3{0, 35, 0}, arm = want - from;
  const float len = std::max(Len(arm), 1.0f);
  const V3 out = arm * (1 / len);
  float wall = RayDistance(from, out, len + 25);
  if (const float stone = grave::Clear(from, out, len + 25); stone >= 0 && (wall < 0 || stone < wall)) wall = stone;
  f.reach = std::min(wall >= 0 ? std::max(wall - 25, 90.0f) : len, f.reach + 250 * dt);
  const V3 eye = from + out * f.reach;

  const V3 to = body - eye;
  const float dist = std::max(Len(to), 1.0f), k = Smooth(f.t / 0.9f);
  V3 look = Lerp(f.dir, to * (1 / dist), k);
  look = look * (1 / std::max(Len(look), 0.01f));
  Put(reinterpret_cast<float*>(cam + kCamEye), eye);
  Put(reinterpret_cast<float*>(cam + kCamTarget), eye + look * (f.focus + (dist - f.focus) * k));
  const float fov = Rd<float>(cam, kCamFov);
  if (fov > 0.05f && fov < 3) Wr<float>(cam, kCamFov, fov * 0.88f);
  g_camMine = true;
  PublishView(cam);
  f.pitch *= std::exp(-dt * 14);
  UpdateBody(p, false, f.pitch, dt);
}

void Frame(float dt, uint8_t* cam) {
  const double now = g_api->NowMs();
  static Buttons was;
  static double wantShot = -1e9;
  const Buttons b = ReadButtons();
  const bool toggle = b.toggle && !was.toggle, shoot = b.shoot && !was.shoot, cancel = b.cancel && !was.cancel;
  was = b;
  if (!b.any) g_holdBlock = false;

  const Player p = Suelle();
  const bool wasOut = g_gun != Gun::Away;
  if (Falling())
    StepFall(p, dt, now);
  else
    UpdateDrawn(p, toggle, cancel, now);
  const bool out = g_gun != Gun::Away;

  // Entra y sale en un cuarto de segundo.
  g_weight = std::clamp(g_weight + (out ? dt : -dt) / 0.25f, 0.0f, 1.0f);
  g_kick = std::max(0.0f, g_kick - dt / 0.18f);
  const float w = Smooth(g_weight);
  Target target;
  if (g_fall.step >= Fall::Down) {
    FallCamera(p, cam, dt);
  } else if (g_weight > 0 && p.model) {
    float* eyeP = reinterpret_cast<float*>(cam + kCamEye);
    float* atP = reinterpret_cast<float*>(cam + kCamTarget);
    const V3 eye0 = Vec(eyeP), at0 = Vec(atP);
    const float len0 = std::max(Len(at0 - eye0), 1.0f);
    const V3 dir = (at0 - eye0) * (1 / len0);
    const float yaw = std::atan2(dir.x, dir.z);
    const V3 right{-std::cos(yaw), 0, std::sin(yaw)};
    const V3 head = PlayerPos(p) + V3{0, static_cast<float>(g_camHeight.load()), 0};
    V3 eye = head + right * static_cast<float>(g_camSide.load()) - dir * static_cast<float>(g_camBack.load());
    // Que no quede del otro lado de una pared ni bajo el piso.
    const V3 arm = eye - head;
    const float armLen = std::max(Len(arm), 1.0f);
    const float wall = RayDistance(head, arm * (1 / armLen), armLen + 15);
    if (wall >= 0) eye = head + arm * (std::max(wall - 15, 10.0f) / armLen);

    if (out && !wasOut) g_focus = len0;
    if (out) {
      ApplyFlash(p.model);  // por si lo cambió en el menú
      TurnPlayer(p, yaw, dt);
      const float skip = std::max(Dot(head - eye, dir), 0.0f) + 40;
      if (g_gun != Gun::Draw) target = FindTarget(eye, dir, skip, g_range.load() * 100.0f);
      // El juego enfoca a la distancia del punto que mira: que se vea nítido lo que apuntas.
      const float focus = std::clamp(target.obj ? target.dist : 1500.0f, 300.0f, 3000.0f);
      g_focus += (focus - g_focus) * (1 - std::exp(-dt * 8));
      if (shoot) wantShot = now;
      // Un clic mientras las saca o se voltea no se pierde: sale en cuanto ve a la mira.
      const bool facing = std::fabs(WrapAngle(yaw - PlayerYaw(p))) < 0.3f;
      if (g_gun == Gun::Ready && facing && !g_pending && !Falling() && now - wantShot < 450 && now - g_shotAt > 220) {
        wantShot = -1e9;
        Shoot(p, target, eye, dir, skip);
      }
      Animate(p);
    } else {
      g_focus += (len0 - g_focus) * (1 - std::exp(-dt * 8));
    }
    const float pitch = w * std::clamp(std::asin(std::clamp(dir.y, -1.0f, 1.0f)), -0.8f, 0.8f);
    UpdateBody(p, out, pitch, dt);
    g_fall.eye = eye;  // de aquí sale la cámara si se cae
    g_fall.dir = dir;
    g_fall.focus = g_focus;
    g_fall.pitch = pitch;
    // Retroceso: sube un pelo y regresa.
    const V3 aim = eye + (dir + V3{0, 0.012f * g_kick * g_kick, 0}) * g_focus;
    Put(eyeP, Lerp(eye0, eye, w));
    Put(atP, Lerp(at0, aim, w));
    const float fov = Rd<float>(cam, kCamFov);
    if (fov > 0.05f && fov < 3) Wr<float>(cam, kCamFov, fov * (1 - 0.12f * w));
    g_camMine = true;
    PublishView(cam);
  } else {
    ForgetBody();
  }
  g_drawWeight = out && g_fall.step < Fall::Down ? w : 0;
  g_drawFall = Falling();
  if (Falling()) {
    g_white = Smooth((g_fall.t - kWhiteAt) / kWhiteFor);
    g_whiteUntil = now + 300;
  }
  g_drawKick = g_kick;
  g_drawLocked = target.reacts;
  g_drawEnemy = target.enemy;
  g_frameAt = now;
}

void SafeFrame(float dt, uint8_t* cam) {
  __try {
    Frame(dt, cam);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    g_broken = true;
    g_gun = Gun::Away;
    g_pending = nullptr;
    g_weight = 0;
    g_drawWeight = 0;
    g_fall = {};
    g_drawFall = false;
    g_deny = false;
    g_white = 0;
    ForgetBody();
    RestoreFlash();
    LOG("SuelleGun: excepcion en el cuadro; queda apagado hasta reiniciar el juego");
  }
}

// El autocentrado: al caminar, la cámara gira sola hacia la espalda del personaje.
// Apuntando no debe: caminar de lado movería la mira. Lo hacen el juego, Controller
// (Camera Autocorrect) y Modern Features (AutoCenter). Los dos primeros se lo saltan
// con la bandera del propio juego para "este cuadro no"; el otro pone el giro después
// de armar la vista, para el cuadro siguiente, así que se regresa al que estaba. Si la
// moviste tú en este cuadro (palanca o ratón), se queda como quedó.
constexpr size_t kCamYaw = 0x48;       // de dónde, a dónde y el de ahora
constexpr size_t kCamYawTime = 0xA0;   // lo que le falta si va girando poco a poco
constexpr size_t kCamLook = 0x818;     // el giro que pidió la palanca o el ratón
uint32_t g_camSkip = 0;                // la bandera; 0 = no se encontró todo

void FindAutoCenter() {
  const uint8_t* skip = aob::FindUnique("80 BF ?? ?? 00 00 00 0F 85 ?? ?? ?? ?? F3 0F 10 87 A0 00 00 00 41 0F 2F C1");
  // La que pone el giro, desde donde lo guarda (el inicio lo pudo enganchar otro plugin).
  const bool yaw = aob::FindUnique("F3 0F 11 47 50 8B D3 F3 0F 11 47 48 F3 0F 11 77 4C F3 0F 11 BF A0 00 00 00");
  size_t look = 0;  // dos: la de la palanca y la del ratón
  aob::FindUnique("F3 0F 58 ?? 18 08 00 00 F3 0F 11 ?? 18 08 00 00", &look);
  const uint32_t off = skip ? Rd<uint32_t>(skip, 2) : 0;
  if (yaw && look && off > 0x700 && off < 0xA00) g_camSkip = off;
  if (g_camSkip)
    LOG("SuelleGun: autocentrado de la camara: bandera +0x%X; apuntando solo la mueves tu", g_camSkip);
  else
    LOG("SuelleGun: no encontre el autocentrado de la camara (%d %d %zu); al caminar apuntando puede girar sola", skip != nullptr,
        yaw, look);
}

uintptr_t HkCam(uint8_t* self, float dt, uint8_t* cam) {
  // Que el juego siga desde su propia vista, no desde la del hombro.
  if (g_camMine) {
    std::memcpy(cam + kCamEye, g_gameView, sizeof g_gameView);
    Wr<float>(cam, kCamFov, g_gameFov);
    g_camMine = false;
  }
  float yaw[3];
  std::memcpy(yaw, self + kCamYaw, sizeof yaw);
  const bool aiming = g_camSkip && g_gun != Gun::Away;
  const bool hold = aiming && Rd<float>(self, kCamLook) == 0 && Rd<float>(self, kCamYawTime) <= 0;
  if (aiming) self[g_camSkip] = 1;
  const uintptr_t r = g_origCam(self, dt, cam);
  if (hold) std::memcpy(self + kCamYaw, yaw, sizeof yaw);
  if (g_broken.load(std::memory_order_relaxed)) return r;
  sg::gfx::Start();
  std::memcpy(g_gameView, cam + kCamEye, sizeof g_gameView);
  g_gameFov = Rd<float>(cam, kCamFov);
  SafeFrame(std::clamp(dt, 0.0f, 0.1f), cam);
  return r;
}

// ---------------------------------------------------------------------------
// Dibujo (hilo de Present)
// ---------------------------------------------------------------------------


void Sprite(gfx::Tex t, float scale, gfx::Color c) {
  const float s = gfx::kArtSize * 0.5f * scale;
  gfx::Quad(t, {640 - s / 2, 360 - s / 2, s, s}, {0, 0, gfx::kArtSize, gfx::kArtSize}, c);
}

constexpr double kBulletMs = 320;  // lo que tarda en borrarse la estela

// La bala, del cañón a donde daba la mira: un destello chico al salir, una raya
// corta que viaja, su estela y una chispa donde pega.
void DrawBullet(const View& v, const Bullet& b, double now) {
  const float t = static_cast<float>(now - b.at);
  if (t < 0 || t > kBulletMs) return;
  // Punto del camino (0 = cañón, 1 = blanco) en la pantalla; `cm` = su ancho real.
  struct Spot {
    float x, y, px;
  };
  const auto spot = [&](float k, float cm) {
    const V3 d = Lerp(b.from, b.to, k) - v.eye;
    const float z = std::max(Dot(d, v.front), 20.0f), f = v.focal / z;
    return Spot{640 + Dot(d, v.right) * f, 360 - Dot(d, v.up) * f, cm * f};
  };
  const auto beam = [&](float k0, float k1, float cm, float least, gfx::Color c0, gfx::Color c1, bool round) {
    const Spot p = spot(k0, cm), q = spot(k1, cm);
    gfx::Beam({p.x, p.y, std::max(p.px, least), c0}, {q.x, q.y, std::max(q.px, least), c1}, round);
  };
  const auto glow = [&](const Spot& p, float size, gfx::Color c) {
    gfx::Quad(gfx::kGlow, {p.x - size / 2, p.y - size / 2, size, size}, {0, 0, gfx::kArtSize, gfx::kArtSize}, c);
  };
  const float head = std::min(t / b.flight, 1.0f), tail = std::clamp((t - 45) / b.flight, 0.0f, 1.0f);
  const float old = 1 - t / static_cast<float>(kBulletMs);
  beam(0, head, 3.5f, 2.6f, {1, 0.90f, 0.72f, 0.15f * old}, {1, 0.93f, 0.80f, 0.60f * old * old}, false);
  if (t < 90) {
    const float k = 1 - t / 90;
    const Spot p = spot(0, 34);
    glow(p, p.px * (0.6f + 0.4f * k), {1, 0.74f, 0.32f, 0.75f * k});
    glow(p, p.px * 0.45f * (0.6f + 0.4f * k), {1, 0.98f, 0.90f, k});
  }
  if (tail < 1) {
    beam(tail, head, 16, 9, {1, 0.62f, 0.20f, 0.65f}, {1, 0.72f, 0.28f, 0.75f}, true);
    beam(tail, head, 6, 4, {1, 0.94f, 0.75f, 1}, {1, 1, 0.94f, 1}, true);
  }
  const float after = (t - b.flight) / 170;
  if (b.impact && after >= 0 && after < 1) {
    const Spot p = spot(1, 110);
    const float size = std::clamp(p.px, 56.0f, 140.0f) * (0.7f + 0.6f * after), a = (1 - after) * (1 - after);
    glow(p, size, {1, 0.80f, 0.42f, 0.8f * a});
    const gfx::Color c{1, 0.98f, 0.90f, a};
    const float w = size * 0.16f;
    gfx::Beam({p.x - size, p.y, w, c}, {p.x + size, p.y, w, c}, true);
    gfx::Beam({p.x, p.y - size, w, c}, {p.x, p.y + size, w, c}, true);
  }
}

void DrawBullets(double now) {
  AcquireSRWLockShared(&g_drawLock);
  const View v = g_view;
  const Bullet bullets[] = {g_bullet, g_bounce};
  ReleaseSRWLockShared(&g_drawLock);
  for (const Bullet& b : bullets) DrawBullet(v, b, now);
}

void DrawCrosshair(float a, double now) {
  const float kick = g_drawKick.load();
  const bool locked = g_drawLocked.load();
  const float hit = static_cast<float>(std::clamp(1 - (now - g_drawHitAt.load()) / 220, 0.0, 1.0));
  // Dorada si el tiro va a romper algo, roja si va a provocar a un enemigo; blanca en el golpe.
  gfx::Color c = !locked              ? gfx::Color{1, 1, 1, 0.85f * a}
                 : g_drawEnemy.load() ? gfx::Color{1, 0.42f, 0.30f, a}
                                      : gfx::Color{1, 0.80f, 0.36f, a};
  c.g += (1 - c.g) * hit;
  c.b += (1 - c.b) * hit;
  static float closed = 0;  // se cierra al fijar
  closed += ((locked ? 1.0f : 0.0f) - closed) * 0.25f;
  Sprite(gfx::kRing, (1.7f - 0.7f * a) * (1 - 0.14f * closed) * (1 + 0.30f * kick + 0.18f * hit), c);
  Sprite(gfx::kDot, 1 + 0.5f * hit, c);
}

void OnFrame(IDXGISwapChain* sc) {
  const float a = g_drawWeight.load();
  const double now = g_api->NowMs();
  const float white = now < g_whiteUntil.load() ? g_white.load() : 0;
  // Si la cámara del campo dejó de correr (menú, evento), no hay mira.
  const bool aiming = a > 0.02f && now - g_frameAt.load() <= 150 && !MenuOpen();
  const bool falling = g_drawFall.load() && now - g_frameAt.load() <= 150;
  if ((!aiming && !falling && white <= 0) || !gfx::Ready()) return;
  if (!gfx::Begin(sc)) return;
  if (aiming || falling) DrawBullets(now);
  if (aiming && !ModTextHidden()) DrawCrosshair(a, now);
  // Más alta que la pantalla: las que no son 16:9 llegan más allá de 0 a 720.
  if (white > 0) gfx::Fill({gfx::VirtualLeft(), -720, gfx::VirtualWidth(), 2160}, {1, 1, 1, white});
  gfx::End();
}

// ---------------------------------------------------------------------------
// Buscar lo necesario
// ---------------------------------------------------------------------------

bool Section(const char* name, uint8_t** start, size_t* size) {
  uint8_t* base = ExeBase();
  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
  for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++s)
    if (std::strncmp(reinterpret_cast<const char*>(s->Name), name, 8) == 0) {
      *start = base + s->VirtualAddress;
      *size = s->Misc.VirtualSize;
      return true;
    }
  return false;
}

// vtable de una clase por su RTTI (igual que AnimViewer, KeyMap y MapSelector).
void** FindVtable(const char* mangled, uint32_t offset) {
  uint8_t* base = ExeBase();
  uint8_t *data, *rdata;
  size_t dataSize, rdataSize;
  if (!Section(".data", &data, &dataSize) || !Section(".rdata", &rdata, &rdataSize)) return nullptr;
  const size_t len = std::strlen(mangled) + 1;
  uint8_t* td = nullptr;
  for (size_t i = 0; i + len <= dataSize && !td; ++i)
    if (data[i] == '.' && std::memcmp(data + i, mangled, len) == 0) td = data + i - 0x10;
  if (!td) return nullptr;
  const uint32_t tdRva = static_cast<uint32_t>(td - base);
  for (size_t i = 0; i + 24 <= rdataSize; i += 4) {
    uint8_t* col = rdata + i;
    if (Rd<uint32_t>(col, 12) != tdRva || Rd<uint32_t>(col, 0) != 1 || Rd<uint32_t>(col, 4) != offset ||
        Rd<uint32_t>(col, 20) != static_cast<uint32_t>(col - base))
      continue;
    const uint64_t colVa = reinterpret_cast<uint64_t>(col);
    for (size_t j = 0; j + 16 <= rdataSize; j += 8)
      if (Rd<uint64_t>(rdata, j) == colVa) return reinterpret_cast<void**>(rdata + j + 8);
  }
  return nullptr;
}

// Campo que regresa una función de una línea: mov eax / movss xmm0, [rcx+campo]; ret.
uint32_t GetterOffset(const void* fn) {
  const auto* p = static_cast<const uint8_t*>(fn);
  if (p[0] == 0x8B && p[1] == 0x81 && p[6] == 0xC3) return Rd<uint32_t>(p, 2);
  if (p[0] == 0xF3 && p[1] == 0x0F && p[2] == 0x10 && p[3] == 0x81 && p[8] == 0xC3) return Rd<uint32_t>(p, 4);
  return 0;
}

// Lugar de un nombre en una tabla de nombres del exe: la que empieza en `head`.
int FindName(const char* head, const char* name) {
  uint8_t *data, *rdata;
  size_t dataSize, rdataSize;
  if (!Section(".data", &data, &dataSize) || !Section(".rdata", &rdata, &rdataSize)) return -1;
  const auto str = [&](const char* s) -> uint64_t {
    const size_t n = std::strlen(s) + 1;
    for (size_t i = 1; i + n <= rdataSize; ++i)
      if (rdata[i] == static_cast<uint8_t>(s[0]) && !rdata[i - 1] && std::memcmp(rdata + i, s, n) == 0)
        return reinterpret_cast<uint64_t>(rdata + i);
    return 0;
  };
  const uint64_t first = str(head), want = str(name);
  if (!first || !want) return -1;
  for (size_t i = 0; i + 8 <= dataSize; i += 8) {
    if (Rd<uint64_t>(data, i) != first) continue;
    for (int k = 1; k < 0x400 && i + 8 * (k + 1) <= dataSize; ++k)
      if (Rd<uint64_t>(data, i + 8 * k) == want) return k;
  }
  return -1;
}

int FindSound(const char* name) { return FindName("SE_CLICK01", name); }

uint8_t* g_hitCheck = nullptr;  // donde el juego revisa si le pegaste a un enemigo

uint8_t* GlobalOf(const uint8_t* getter) {  // mov rax, [rip+d]; ret
  return getter[0] == 0x48 && getter[1] == 0x8B && getter[2] == 0x05 && getter[7] == 0xC3 ? aob::Rel32(getter + 3)
                                                                                         : nullptr;
}

// Lo de caminar mientras apunta. Si algo no está, se queda quieta como antes.
// Dónde tiene el juego la tecla y el botón de correr (ver KeepRun).
void FindRunInput() {
  // Tecla: cmp ecx, 0x69; ja; mov r8, [teclado]; ...; lea rax, [tabla]; mov r9d, [rax+rcx*8+0x20].
  if (uint8_t* k = aob::FindUnique(
          "83 F9 69 77 ?? 4C 8B 05 ?? ?? ?? ?? 4D 85 C0 74 ?? 48 63 C1 48 8D 0C 80 48 8D 05 ?? ?? ?? ?? 44 8B 4C C8 20"))
    g_keyMap = aob::Rel32(k + 27);
  // Botón: movsxd rdx, [base + r8*4 + tabla]; test rcx, rcx.
  if (uint8_t* b = aob::FindUnique("4B 63 94 86 ?? ?? ?? ?? 48 85 C9 74"))
    g_padMap = ExeBase() + Rd<uint32_t>(b, 4);
  // XInput: lea rax, [tabla]; mov r8d, 7 (dos por vuelta).
  if (uint8_t* x = aob::FindUnique("48 8D 05 ?? ?? ?? ?? 41 B8 07 00 00 00 0F B7 48 04 48 8D 40 10"))
    g_xinputMap = aob::Rel32(x + 3);
  if (!g_keyMap || !g_padMap || !g_xinputMap)
    LOG("SuelleGun: no encontre el boton de correr (teclas %d, mando %d, XInput %d); apuntando no correra", !!g_keyMap,
        !!g_padMap, !!g_xinputMap);
  else
    LOG("SuelleGun: correr: tabla de teclas exe+0x%llX, boton del mando %d", Rva(g_keyMap),
        Rd<int>(g_padMap, kRunButton * 4));
}

void FindWalk() {
  // Play empieza con cmp [modelo+campo], -1; je fin.
  g_playOff = Rd<uint32_t>(g_play, 14);
  void** mode = FindVtable(".?AVUserModeNormal@FMBrainUser@@");
  uint8_t* up = mode ? static_cast<uint8_t*>(mode[1]) : nullptr;
  // Corre si va a más de 0.6 de su velocidad; luego ve qué animación trae puesta.
  uint8_t* run = up ? aob::FindIn(up, 0x400,
                                  "F3 0F 10 83 ?? ?? 00 00 41 0F 28 F0 F3 0F 59 05 ?? ?? ?? ?? 48 8B 43 20 F3 0F 10 3D "
                                  "?? ?? ?? ?? F3 41 0F 5E F2 8B 88 ?? ?? 00 00")
                    : nullptr;
  const bool move = up && aob::FindIn(up, 0x300, "0F 11 73 54 E8");
  // El botón de correr cuando es de apretar y soltar.
  uint8_t* toggle = aob::FindUnique("80 BB ?? ?? 00 00 00 0F 94 C0 88 83 ?? ?? 00 00 88 05");
  if (run && move && toggle) {
    g_brainSpeed = Rd<uint32_t>(run, 4);
    g_chrMotion = Rd<uint32_t>(run, 39);
    g_brainRun = Rd<uint32_t>(toggle, 2);
    g_modeVt = mode;
    // Luego: mov [rbx+dash], al; test al, al; je; movss xmm9, 1.5.
    if (uint8_t* dash = aob::FindIn(toggle, 0xC0, "88 83 ?? ?? 00 00 84 C0 74 ?? F3 44 0F 10 0D"))
      g_brainDash = Rd<uint32_t>(dash, 2);
    FindRunInput();
  }
  // El armador de poses y quien lo llama en Chara:
  //   movsxd rax, [rcx-4]; sub rcx, rax; sub rcx, A; jmp f     f: ... add rcx, -B; jmp armador
  g_buildPose = reinterpret_cast<BuildPose_t>(aob::FindUnique(
      "40 55 41 54 41 55 41 56 41 57 48 83 EC 60 48 8D 6C 24 30 48 8B 51 78 0F B7 41 20 44 8B 49 24"));
  for (uint32_t offset = 0x400; g_buildPose && !g_poseVt && offset < 0xC00; offset += 8) {
    void** vt = FindVtable(".?AVChara@@", offset);
    const uint8_t* f = vt ? static_cast<const uint8_t*>(vt[kVtPose]) : nullptr;
    if (!f || std::memcmp(f, "\x48\x63\x41\xFC\x48\x2B\xC8\x48\x81\xE9", 10) != 0 || f[14] != 0xE9) continue;
    const uint8_t* g = aob::Rel32(f + 15);
    const uint8_t* add = aob::FindIn(const_cast<uint8_t*>(g), 0x40, "48 81 C1 ?? ?? FF FF E9");
    if (!add || aob::Rel32(add + 8) != reinterpret_cast<uint8_t*>(g_buildPose)) continue;
    g_poseAdjust = Rd<int>(add, 3) - Rd<int>(f, 10);
    g_poseVt = vt;
  }
  LOG("SuelleGun: caminar: modo exe+0x%llX, velocidad +0x%X, correr +0x%X/+0x%X, animacion +0x%X, Play +0x%X; pose "
      "exe+0x%llX (vtable exe+0x%llX, %d)",
      Rva(g_modeVt), g_brainSpeed, g_brainRun, g_brainDash, g_chrMotion, g_playOff, Rva(reinterpret_cast<void*>(g_buildPose)),
      Rva(g_poseVt), g_poseAdjust);
}

// Las pisadas de FMPlayer. Null si no son como se esperan: al apuntar no suenan.
void** FindFeet() {
  void** vt = FindVtable(".?AVFMPlayer@@");
  uint8_t* f = vt ? static_cast<uint8_t*>(vt[kVtFeet]) : nullptr;
  // Qué animación trae: 11, 21, o 72 (caer). Luego su principio y su fin, y el
  // tiempo del modelo (+0x18 +0x0C).
  if (!f || !aob::FindIn(f, 0x100, "83 F8 0B 0F 84 ?? ?? ?? ?? 83 F8 15 0F 84 ?? ?? ?? ?? 83 F8 48 0F 85") ||
      !aob::FindIn(f, 0x700, "48 8B 46 10 48 8B 4E 18 F3 44 0F 10 40 24"))
    return nullptr;
  const uint8_t* range = aob::FindIn(f, 0x700, "48 83 C1 18 ?? ?? ?? ?? ?? 44 0F 29 84 24 ?? ?? ?? ?? C7 45 78 00 00 00 00 E8 "
                                              "?? ?? ?? ?? F3 0F 10 4D 78 F3 0F 10 45 70");
  if (!range || std::memcmp(aob::Rel32(range + 26), "\x8B\x41\x10\x89\x02\x8B\x41\x14\x41\x89\x00\xC3", 12) != 0)
    return nullptr;
  return vt + kVtFeet;
}

bool FindGame(void*** normal, void*** camera) {
  // Play(modelo, número, división, mezcla, sinObjetos).
  g_play = reinterpret_cast<PlayModel_t>(
      aob::FindUnique("48 8B C4 48 89 70 20 57 48 83 EC 50 83 B9 ?? ?? 00 00 FF 8B F2 48 8B F9 0F 84"));
  // El constructor de FMPlayer termina con SetPlayer(this) (mov [rip+d], rcx; ret).
  if (uint8_t* ctor = aob::FindUnique(
          "41 C7 87 ?? ?? 00 00 00 00 34 43 49 8B CF 49 C7 87 ?? ?? 00 00 00 00 80 3F 41 C6 87 ?? ?? 00 00 01 E8")) {
    const uint8_t* sp = aob::Rel32(ctor + 34);
    if (sp[0] == 0x48 && sp[1] == 0x89 && sp[2] == 0x0D && sp[7] == 0xC3)
      g_playerPtr = reinterpret_cast<uint8_t* const*>(aob::Rel32(sp + 3));
  }
  // La que prende y apaga los modelos de action_dope_list.xml (ver AnimViewer).
  uint8_t* md = aob::FindUnique("4C 8B DC 49 89 4B 08 55 41 57 49 8D 6B A1 48 81 EC E8 00 00 00 48 8B 41 10");
  if (md && md[0xD6] == 0x8B && md[0xD7] == 0x82 && md[0xDC] == 0x48 && md[0xDD] == 0x81 && md[0xDE] == 0xC2 &&
      md[0x1CC] == 0xE8 && md[0x28D] == 0x42 && md[0x28E] == 0x0F && md[0x28F] == 0xB6 && md[0x452] == 0xFF &&
      md[0x453] == 0x90) {
    const uint8_t* kids = aob::Rel32(md + 0x1CD);  // copiaObjetos: cmp [rcx+inicio], rax
    if (kids[0x17] == 0x48 && kids[0x18] == 0x39 && kids[0x19] == 0x81) {
      g_charaOff = Rd<uint32_t>(md, 0xD8);
      g_weapons = Rd<uint32_t>(md, 0xDF);
      g_visibleOff = Rd<uint32_t>(md, 0x292);
      g_setVisibleSlot = Rd<uint32_t>(md, 0x454) / 8;
      g_objects = Rd<uint32_t>(kids, 0x1A);
    }
  }
  // Administrador de objetos del campo (el mismo patrón que TwinFollow).
  if (uint8_t* gim = aob::FindUnique(
          "E8 ?? ?? ?? ?? 48 8B 58 18 48 8B 40 20 48 3B D8 74 ?? 66 0F 1F 44 00 00 48 8B 0B 83 79 38 21"))
    g_gimMgr = reinterpret_cast<uint8_t* const*>(GlobalOf(aob::Rel32(gim + 1)));
  // Colisión de la cámara: mundo = [f()+0x60]; Rayo(mundo, &choque, &rayo, largo, máscara).
  if (uint8_t* ray = aob::FindUnique(
          "E8 ?? ?? ?? ?? 41 0F 28 DC C7 44 24 20 ?? ?? 00 00 4C 8D 44 24 58 48 8D 55 80 48 8B 48 60 E8 ?? ?? ?? ?? "
          "80 7D A8 00")) {
    g_worldOwner = reinterpret_cast<GetPtr_t>(aob::Rel32(ray + 1));
    g_rayMask = Rd<uint32_t>(ray, 13);
    g_raycast = reinterpret_cast<Raycast_t>(aob::Rel32(ray + 31));
  }
  // PlaySound(args): id, volumen y lo demás, sin lugar en el mundo.
  g_playSound = reinterpret_cast<PlaySound_t>(
      aob::FindUnique("48 89 5C 24 18 48 89 7C 24 20 55 48 8B EC 48 81 EC 80 00 00 00 48 63 39 48 8B D9 83 FF FF 7F"));
  g_shotSound = FindSound("SE_GUN01");
  g_hitSound = FindSound("SE_FIELDHIT01");
  g_stoneSound = FindSound("SE_HIT_STONE01");
  g_hurtSound = FindSound("SE_HIT_SHOT01");

  // Administrador de personajes: donde FMStateNormal revisa si le pegaste a un enemigo.
  if (uint8_t* p = aob::FindUnique(
          "E8 ?? ?? ?? ?? 0F B6 D8 E8 ?? ?? ?? ?? 48 8B C8 0F B6 D3 E8 ?? ?? ?? ?? 84 C0 75")) {
    g_npcMgr = reinterpret_cast<uint8_t* const*>(GlobalOf(aob::Rel32(p + 9)));
    g_hitCheck = aob::Rel32(p + 20);
    // Que los campos sigan donde se esperan.
    void** vt = FindVtable(".?AVFMBrainEnemy@@");
    if (g_npcMgr && vt &&
        aob::FindIn(g_hitCheck, 0x180,
                    "80 BE DC 00 00 00 00 0F 84 ?? ?? ?? ?? 48 8B 4E 18 48 85 C9 0F 84 ?? ?? ?? ?? 80 BE E0 00 00 00 00") &&
        aob::FindIn(static_cast<uint8_t*>(vt[kVtSeesYou]), 0x30, "FF 90 B0 00 00 00"))
      g_enemyBrainVt = vt;
  }

  // Acción (personaje, número) de action_dope_list.xml, donde el juego copia los
  // datos de un efecto de otra acción (CActNo).
  if (uint8_t* p = aob::FindUnique(
          "48 8B 0D ?? ?? ?? ?? 44 8B B0 ?? ?? 00 00 48 85 C9 75 0C E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8B 43 18 "
          "41 8B D6 44 8B 80 90 00 00 00 E8")) {
    g_actList = reinterpret_cast<uint8_t* const*>(aob::Rel32(p + 3));
    g_actChara = Rd<uint32_t>(p, 10);
    g_getAct = reinterpret_cast<GetAct_t>(aob::Rel32(p + 46));
  }

  // El administrador de objetos, cuando no hay ninguno cerca: quita el globo.
  if (uint8_t* p = aob::FindUnique("E8 ?? ?? ?? ?? 48 8B C8 33 D2 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? F3 0F 10 0D ?? ?? ?? ?? "
                                   "48 8B C8 E8")) {
    g_hud = reinterpret_cast<GetPtr_t>(aob::Rel32(p + 1));
    g_dropButton = reinterpret_cast<DropButton_t>(aob::Rel32(p + 11));
    // Y que escoja al más cercano con el lugar 33: call [rax+108h]; comiss xmm7, xmm0.
    if (aob::FindIn(p, 0x300, "FF 90 08 01 00 00 0F 2F F8")) g_gimVt = FindVtable(".?AVFMGimmickBase@@");
  }

  g_brainVt = FindVtable(".?AVFMBrainUser@@");
  g_wandVt = FindVtable(".?AVFMGimmickBehaviorWandAction@@");
  g_waitVt = FindVtable(".?AVFMGimmickReactCmpAfterCollect@@");
  *normal = FindVtable(".?AVFMStateNormal@@");
  *camera = FindVtable(".?AVCameraCFieldMap@@");
  if (g_brainVt) {
    g_brainTime = GetterOffset(g_brainVt[13]);
    g_brainAttacking = GetterOffset(g_brainVt[40]);
    g_brainAttack = GetterOffset(g_brainVt[41]);
  }
  // Vida en 1: el jugador ya puede rematar (cmp eax, 1; jne; mov [rsi+campo], al).
  if (g_wandVt)
    if (uint8_t* f = aob::FindIn(static_cast<uint8_t*>(g_wandVt[2]), 0x300, "83 F8 01 75 06 88 86 ?? ?? 00 00"))
      g_playerFinish = Rd<uint32_t>(f, 7);
  LOG("SuelleGun: Play exe+0x%llX, jugadora exe+0x%llX, objetos exe+0x%llX, rayo exe+0x%llX (0x%X), sonido exe+0x%llX "
      "(SE_GUN01 = %d)",
      Rva(reinterpret_cast<void*>(g_play)), Rva(g_playerPtr), Rva(g_gimMgr), Rva(reinterpret_cast<void*>(g_raycast)),
      g_rayMask, Rva(reinterpret_cast<void*>(g_playSound)), g_shotSound);
  LOG("SuelleGun: cerebro +0x%X +0x%X +0x%X, remate +0x%X, personaje +0x%X, listas +0x%X +0x%X, visible +0x%X, "
      "lugar %zu; vtables %llX %llX %llX %llX",
      g_brainTime, g_brainAttacking, g_brainAttack, g_playerFinish, g_charaOff, g_weapons, g_objects, g_visibleOff,
      g_setVisibleSlot, Rva(g_brainVt), Rva(g_wandVt), Rva(*normal), Rva(*camera));
  LOG("SuelleGun: efectos exe+0x%llX (lista exe+0x%llX, +0x%X), espera del golpe exe+0x%llX",
      Rva(reinterpret_cast<void*>(g_getAct)), Rva(g_actList), g_actChara, Rva(g_waitVt));
  LOG("SuelleGun: globos: objetos exe+0x%llX, quitar exe+0x%llX", Rva(g_gimVt),
      Rva(reinterpret_cast<void*>(g_dropButton)));
  LOG("SuelleGun: personajes exe+0x%llX, cerebro de enemigo exe+0x%llX, SE_FIELDHIT01 = %d", Rva(g_npcMgr),
      Rva(g_enemyBrainVt), g_hitSound);
  return g_play && g_playerPtr && g_charaOff && g_gimMgr && g_brainTime && g_brainAttacking && g_brainAttack &&
         g_playerFinish && *normal && *camera;
}

// ---------------------------------------------------------------------------
// Opciones e inicio
// ---------------------------------------------------------------------------

int ParseKey(const wchar_t* s) {
  if (!s || !*s) return 0;
  if ((s[0] == L'F' || s[0] == L'f') && s[1]) {
    const int n = _wtoi(s + 1);
    if (n >= 1 && n <= 12) return VK_F1 + n - 1;
  }
  if (!s[1]) {
    const wchar_t c = static_cast<wchar_t>(towupper(s[0]));
    if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) return c;
  }
  if (_wcsicmp(s, L"INSERT") == 0) return VK_INSERT;
  if (_wcsicmp(s, L"HOME") == 0) return VK_HOME;
  if (_wcsicmp(s, L"END") == 0) return VK_END;
  if (_wcsicmp(s, L"DELETE") == 0) return VK_DELETE;
  return 0;
}

void OnBool(int32_t v, void* user) { *static_cast<std::atomic<bool>*>(user) = v != 0; }
void OnInt(int32_t v, void* user) { *static_cast<std::atomic<int>*>(user) = v; }
void OnKey(int32_t v, void*) {
  if (v) g_key = v;
}

// El loader de Lydie puede ser otro: SetPluginDescription solo si de veras es suya.
bool InLoader(const void* fn) {
  HMODULE a = nullptr, b = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  return fn && GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(fn), &a) &&
         GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(g_api->Log), &b) && a == b;
}

void Options(const std::wstring& ini) {
  const auto num = [&](const wchar_t* key, int def, int lo, int hi) {
    return std::clamp(static_cast<int>(GetPrivateProfileIntW(L"SuelleGun", key, def, ini.c_str())), lo, hi);
  };
  g_enabled = num(L"Enabled", 1, 0, 1) != 0;
  g_padButton = num(L"ControllerButton", 1, 0, 1) != 0;
  g_angryJump = num(L"AngryJump", 1, 0, 1) != 0;
  wchar_t buf[32];
  GetPrivateProfileStringW(L"SuelleGun", L"Key", L"G", buf, 32, ini.c_str());
  if (const int k = ParseKey(buf)) g_key = k;
  g_holdA = num(L"HoldFrameA", g_holdA, 0, 80);
  g_holdB = num(L"HoldFrameB", g_holdB, g_holdA + 1, 85);
  g_lastFrame = num(L"LastFrame", g_lastFrame, g_holdB + 1, 90);
  // En el orden de grave::Mode.
  static const char* const kGraveLabels[] = {"Original", "Mother's grave", "Whole cemetery"};
  static const wchar_t* const kGraveValues[] = {L"Original", L"Mother", L"Cemetery"};
  GetPrivateProfileStringW(L"SuelleGun", L"Graves", kGraveValues[grave::kMother], buf, 32, ini.c_str());
  for (int i = 0; i < 3; ++i)
    if (_wcsicmp(buf, kGraveValues[i]) == 0) g_graves = i;

  struct IntOpt {
    std::atomic<int>* v;
    const wchar_t* key;
    const char *label, *help;
    int lo, hi, step;
  };
  const IntOpt ints[] = {
      {&g_damage, L"Damage", "Shot damage", "A kick does 1. Most objects have 5.", 1, 5, 1},
      {&g_range, L"Range", "Range (meters)", "", 5, 100, 5},
      {&g_weak, L"OneShotLevels", "One-shot weak enemies",
       "Common enemies this many levels below your party, without a battle. 0 turns it off.", 0, 50,
       1},
      {&g_angrySpeed, L"AngrySpeed", "Angry enemies (% per shot)",
       "Those that survive a shot chase you this much faster, up to 3 shots. 0 turns it off.", 0, 100,
       5},
      {&g_flash, L"MuzzleFlash", "Muzzle flash (%)", "The battle one, at this size. 0 removes it.", 0, 100,
       5},
      {&g_walk, L"WalkSpeed", "Aim walk speed", "In centimeters per second. 0 keeps her still.", 0, 340,
       20},
      {&g_camBack, L"CameraDistance", "Camera distance", "Behind her, in centimeters.", 120, 300, 5},
      {&g_camSide, L"CameraShoulder", "Camera shoulder", "Left shoulder below 0, right shoulder above 0. In centimeters.", -80,
       80, 5},
      {&g_camHeight, L"CameraHeight", "Camera height", "From the floor, in centimeters.", 90, 180, 5},
  };
  for (const IntOpt& i : ints) *i.v = num(i.key, i.v->load(), i.lo, i.hi);
  if (!BarrelHasOptions(g_api)) return;

  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = "SuelleGun";
  o.section = L"SuelleGun";
  const auto addBool = [&](std::atomic<bool>* v, const wchar_t* key, const char* label, const char* help) {
    o.type = BARREL_OPTION_BOOL;
    o.label = label;
    o.help = help;
    o.key = key;
    o.value = v->load();
    o.onChange = &OnBool;
    o.user = v;
    g_api->AddOption(&o);
  };
  addBool(&g_enabled, L"Enabled", "Enabled", "");

  o.type = BARREL_OPTION_KEY;
  o.label = "Keyboard key";
  o.help = "Draws the guns and puts them away. Left click shoots.";
  o.key = L"Key";
  o.value = g_key.load();
  o.onChange = &OnKey;
  g_api->AddOption(&o);

  addBool(&g_padButton, L"ControllerButton", "Controller: D-pad Down",
          "Draws the guns and puts them away. R2 shoots.");

  for (const IntOpt& i : ints) {
    o.type = BARREL_OPTION_INT;
    o.onChange = &OnInt;
    o.label = i.label;
    o.help = i.help;
    o.key = i.key;
    o.value = i.v->load();
    o.minValue = i.lo;
    o.maxValue = i.hi;
    o.step = i.step;
    o.user = i.v;
    g_api->AddOption(&o);
    if (i.v == &g_angrySpeed)
      addBool(&g_angryJump, L"AngryJump", "Angry enemies jump",
              "Over short obstacles, with one of their own attacks.");
  }

  o.type = BARREL_OPTION_CHOICE;
  o.label = "Disrespecting the dead";
  o.help = "Shoot there and the bullet comes back. It is a real defeat: she loses part of the basket and wakes up at home.";
  o.key = L"Graves";
  o.value = g_graves.load();
  o.choiceLabels = kGraveLabels;
  o.choiceValues = kGraveValues;
  o.choiceCount = 3;
  o.onChange = &OnInt;
  o.user = &g_graves;
  g_api->AddOption(&o);

  if (BarrelHasPluginDescription(g_api) && InLoader(reinterpret_cast<const void*>(g_api->SetPluginDescription)))
    g_api->SetPluginDescription("SuelleGun",
                                "Break objects, provoke enemies from afar and defeat the weak ones without a battle. "
                                "Only with Suelle; her kick stays the same.");
}

// Los enemigos: que te sigan viendo de lejos, su velocidad, su ícono y el brinco.
void HookEnemies() {
  if (!g_enemyBrainVt) {
    LOG("SuelleGun: no se encontro a los enemigos; los tiros no los provocan");
    return;
  }
  g_origSeesYou = reinterpret_cast<BrainAsk_t>(g_enemyBrainVt[kVtSeesYou]);
  g_origNearHome = reinterpret_cast<BrainAsk_t>(g_enemyBrainVt[kVtNearHome]);
  SetSlot(g_enemyBrainVt + kVtSeesYou, reinterpret_cast<void*>(&HkSeesYou));
  SetSlot(g_enemyBrainVt + kVtNearHome, reinterpret_cast<void*>(&HkNearHome));
  // Su velocidad de correr: [renglón de su tipo + 0x18] en metros.
  if (aob::FindIn(static_cast<uint8_t*>(g_enemyBrainVt[kVtMoveSpeed]), 0x80, "F3 0F 10 43 18 F3 0F 59 05")) {
    g_origMoveSpeed = reinterpret_cast<MoveSpeed_t>(g_enemyBrainVt[kVtMoveSpeed]);
    SetSlot(g_enemyBrainVt + kVtMoveSpeed, reinterpret_cast<void*>(&HkMoveSpeed));
  }
  // Poner ícono: hud = f(); Ícono(hud, etiqueta del modelo, ícono, personaje).
  void** enemyVt = FindVtable(".?AVFMEnemy@@");
  if (enemyVt && aob::FindIn(static_cast<uint8_t*>(enemyVt[kVtSetIcon]), 0x40,
                             "48 8B 53 10 4C 8B CB 44 8B C7 48 8B C8 8B 92 F4 05 00 00 E8")) {
    g_origSetIcon = reinterpret_cast<SetIcon_t>(enemyVt[kVtSetIcon]);
    SetSlot(enemyVt + kVtSetIcon, reinterpret_cast<void*>(&HkSetIcon));
  }
  if (!g_origMoveSpeed || !g_origSetIcon) LOG("SuelleGun: los enemigos provocados no se enojan");
  leap::Game jump;
  jump.api = g_api;
  jump.brain = g_enemyBrainVt;
  jump.enemy = enemyVt;
  jump.npcMgr = g_npcMgr;
  jump.player = g_playerPtr;
  jump.charaNumber = g_charaOff;
  jump.setSlot = &SetSlot;
  jump.ray = &CastRay;
  jump.action = &ActionOf;
  jump.script = &EnemyScript;
  jump.angry = &IsProvoked;
  jump.angryIcon = &AngryIcon;
  jump.on = &g_angryJump;
  if (!g_raycast || !leap::Init(jump)) LOG("SuelleGun: los enemigos provocados no brincan los obstaculos");
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1) return;
  g_api = api;
  const wchar_t* exe = api->exePath ? wcsrchr(api->exePath, L'\\') : nullptr;
  if (!exe || _wcsicmp(exe + 1, L"Atelier_Lydie_and_Suelle_DX.exe") != 0) {
    LOG("SuelleGun: solo funciona en Atelier Lydie & Suelle DX; no hace nada aqui");
    return;
  }
  void **normal = nullptr, **camera = nullptr;
  if (!FindGame(&normal, &camera)) {
    LOG("SuelleGun: falta algo de lo de arriba en esta version del juego; no hace nada");
    return;
  }
  if (!g_raycast) LOG("SuelleGun: sin el rayo del juego; se podra disparar a traves de las paredes");
  if (!g_playSound || g_shotSound < 0) LOG("SuelleGun: no se encontro el sonido; los tiros no suenan");
  const MH_STATUS st = MH_Initialize();
  if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("SuelleGun: MinHook no arranco (%s)", MH_StatusToString(st));
    return;
  }
  Options(std::wstring(api->gameDir) + L"BarrelLoader.ini");

  // Encadenan con quien ya las haya cambiado (AnimViewer, EventSelector...).
  g_origNormal = reinterpret_cast<StateUpdate_t>(normal[3]);
  g_origCam = reinterpret_cast<CamUpdate_t>(camera[4]);
  g_origWandCheck = reinterpret_cast<WandCheck_t>(g_wandVt[2]);
  g_origWandReady = reinterpret_cast<WandReady_t>(g_wandVt[1]);
  if (!SetSlot(normal + 3, reinterpret_cast<void*>(&HkNormal)) ||
      !SetSlot(g_wandVt + 2, reinterpret_cast<void*>(&HkWandCheck)) ||
      !SetSlot(g_wandVt + 1, reinterpret_cast<void*>(&HkWandReady)) ||
      !SetSlot(camera + 4, reinterpret_cast<void*>(&HkCam))) {
    LOG("SuelleGun: no se pudieron cambiar las vtables");
    return;
  }
  FindAutoCenter();
  FindWalk();
  if (g_modeVt) {
    g_origMode = reinterpret_cast<ModeUpdate_t>(g_modeVt[1]);
    SetSlot(g_modeVt + 1, reinterpret_cast<void*>(&HkWalk));
  }
  if (g_poseVt) {
    g_origPose = reinterpret_cast<BuildPose_t>(g_poseVt[kVtPose]);
    SetSlot(g_poseVt + kVtPose, reinterpret_cast<void*>(&HkPose));
  }
  if (!g_modeVt || !g_poseVt) LOG("SuelleGun: falta algo para caminar; con las pistolas afuera se queda quieta");
  if (void** feet = g_modeVt && g_poseVt ? FindFeet() : nullptr) {
    g_origFeet = reinterpret_cast<Feet_t>(*feet);
    SetSlot(feet, reinterpret_cast<void*>(&HkFeet));
    LOG("SuelleGun: pisadas exe+0x%llX", Rva(reinterpret_cast<void*>(g_origFeet)));
  } else {
    LOG("SuelleGun: no encontre las pisadas; al caminar apuntando no suenan");
  }
  if (g_waitVt) {
    g_origWaitDone = reinterpret_cast<WaitDone_t>(g_waitVt[6]);
    SetSlot(g_waitVt + 6, reinterpret_cast<void*>(&HkWaitDone));
  }
  if (g_gimVt) {  // sus clases se cambian al sacar las pistolas (QuietGimmicks)
    g_origDistance = reinterpret_cast<Distance_t>(g_gimVt[kVtGimDistance]);
    g_origCanTalk = reinterpret_cast<CanTalk_t>(g_brainVt[kVtCanTalk]);
    SetSlot(g_brainVt + kVtCanTalk, reinterpret_cast<void*>(&HkCanTalk));
  } else {
    LOG("SuelleGun: los globos de accion se siguen viendo con las pistolas afuera");
  }
  HookEnemies();
  // Antes de HookEnters, que se encadena en la misma entrada.
  if (!g_enemyBrainVt || !defeat::Init({api, g_hitCheck, FindVtable(".?AVFMStateEncount@@"),
                                        FindVtable(".?AVBtlCharaMonster@@"), g_npcMgr, g_playerPtr, &SetSlot}))
    LOG("SuelleGun: falta algo para vencer de un tiro; los tiros solo provocan");
  if (!notice::Init()) LOG("SuelleGun: el aviso de materiales se queda donde lo pone el juego");
  grave::Game tomb;
  tomb.api = api;
  tomb.hill = FindName("FIELDMAP_S01_I_ATELIER_01", "FIELDMAP_S14_T_HILL");
  tomb.ray = &RayDistance;
  Section(".text", &tomb.text, &tomb.textSize);
  if (!g_raycast || !grave::Init(tomb)) LOG("SuelleGun: falta algo para la tumba; dispararle no hace nada");
  const int leaving = HookEnters(std::make_index_sequence<std::size(kLeaving)>{});
  if (HANDLE t = CreateThread(nullptr, 0, &InstallInput, nullptr, 0, nullptr)) CloseHandle(t);
  gfx::Init(api->Log, api->gameDir, &OnFrame);
  LOG("SuelleGun: listo (tecla 0x%X, %d de %zu estados que las guardan)", g_key.load(), leaving, std::size(kLeaving));
}
