// LydieTime — el tiempo de Lydie & Suelle, en Firis.
//
// Firis (original):
//   - El reloj solo camina cuando Firis camina: cada cierta distancia suma 40
//     minutos de golpe. Recolectar cuesta 30 minutos.
//   - La luz de cada mapa trae 4 posiciones del sol (madrugada, día, tarde y
//     noche). Al cambiar de franja el juego las mezcla en 5 segundos: las
//     sombras se quedan quietas horas y luego se barren de golpe.
//   - Hay zonas del terreno con clima propio. Se revisan en cada cuadro: pisar
//     la orilla cambia el cielo, y salir lo regresa, cada vez.
//
// Lydie & Suelle: el reloj suma 1 minuto cada medio segundo mientras andas por
// el mapa, recolectar no cuesta tiempo, el sol y la luna se mueven de continuo
// y el cielo se mezcla en 15 segundos. El motor es el mismo en los dos juegos
// (la función que pone las luces y el campo que desvanece la sombra están en
// los dos); lo que no está en Firis es quien mueve el sol.
//
// Qué hace el plugin, cada cosa con su opción:
//   Clock         Suma el minuto cada medio segundo en el estado normal del
//                 mapa y se come lo que suma caminar. Batallas, síntesis,
//                 viajes, eventos y derrotas siguen costando lo suyo.
//   Gathering     Se come los 30 minutos de recolectar.
//   Sun           Después de que el juego actualiza el cielo, pone la luz
//                 principal donde va el sol (o la luna) a esa hora. Solo en los
//                 mapas donde el juego ya lo movía; cuevas, interiores y el
//                 taller se quedan como son.
//   WeatherZones  Las zonas siguen ahí (hay cosas del juego que dependen de
//                 ellas), pero hay que estar un rato adentro o afuera para que
//                 el cielo cambie.
//
// No toca la partida por su cuenta: usa el mismo AddTime del juego.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

#include "aob.h"
#include "barrel.h"
#include "sunpath.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

std::atomic<bool> g_realTime{true};
std::atomic<bool> g_freeGathering{true};
std::atomic<bool> g_movingSun{true};
std::atomic<bool> g_steadyZones{true};

// --- constantes de Lydie & Suelle --------------------------------------------
constexpr float kSecondsPerMinute = 0.5f;  // 1 minuto del juego
constexpr float kSkyBlend = 15.0f;         // segundos que tarda el cielo en cambiar

// Zonas de clima: segundos seguidos adentro / afuera para cambiar.
constexpr float kZoneEnter = 4.0f;
constexpr float kZoneLeave = 8.0f;

// Razones de AddTime.
enum : int32_t { kReasonWalk = 0, kReasonGather = 5 };

// --- estructuras del juego ---------------------------------------------------
// Administrador del cielo.
constexpr size_t kSkyScene = 0x10;
constexpr size_t kSkyInZone = 0x322;  // el clima de ahora lo puso una zona
// Escena.
constexpr size_t kSceneLights = 0x100;
constexpr size_t kSceneParams = 0x530;
constexpr size_t kSceneShadowFade = 0x940;
// Luces: 32 bytes cada una (dirección, color), y cuántas hay.
constexpr size_t kLightArray = 0x18;
constexpr size_t kLightCount = 0x3FC;
// Parámetros de luz del mapa: 12 bloques (clima * 4 + franja) y el de ahora.
constexpr size_t kBlocks = 0x10;
constexpr size_t kBlockSize = 0x1694;
constexpr size_t kCurrentBlock = 0x10F00;
constexpr size_t kBlockPitch = 0x3A0;
constexpr size_t kBlockYaw = 0x3A4;
// Firis y la zona del terreno que pisa.
constexpr size_t kPlayerArea = 0x28;
constexpr size_t kAreaWeather = 0x38;  // clima + 1; 0 = sin clima propio
// Tabla de mapas.
constexpr size_t kMapEntry = 0x60;
constexpr size_t kMapNoShadow = 0x39;

template <class T>
T& At(void* base, size_t off) {
  return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off);
}

using AddTime_t = void (*)(int32_t days, int32_t hours, int32_t minutes, int32_t reason);
using NormalUpdate_t = bool (*)(void* state, float dt);
using SkyUpdate_t = void (*)(uint8_t* sky, float dt);
using ZoneWeather_t = void (*)(uint8_t* sky);
using SetLight_t = void (*)(void* lights, const void* light, int32_t index);
using ApplySky_t = void (*)(void* scene);
using Getter_t = uint8_t* (*)();
using Lock_t = void (*)(void* lock);
using Predicate_t = bool (*)();
using GetFieldIndex_t = int32_t (*)(const void* mgr);

AddTime_t g_origAddTime = nullptr;
NormalUpdate_t g_origNormalUpdate = nullptr;
SkyUpdate_t g_origSkyUpdate = nullptr;
ZoneWeather_t g_origZoneWeather = nullptr;

SetLight_t g_setLight = nullptr;
ApplySky_t g_applySky = nullptr;
Getter_t g_getPlayer = nullptr;
Getter_t g_getFieldUi = nullptr;  // lo que AddTime toca; el juego lo aparta con un candado
Lock_t g_lock = nullptr;
Lock_t g_unlock = nullptr;
Predicate_t g_hasNoSky = nullptr;
GetFieldIndex_t g_getFieldIndex = nullptr;

const int32_t* g_hour = nullptr;
const int32_t* g_minute = nullptr;
const int32_t* g_frozen = nullptr;       // != 0: el juego (o un evento) tiene el tiempo parado
const uint8_t* g_updatePaused = nullptr;  // != 0: el estado normal no hace nada
float* g_skyBlend = nullptr;
float g_origSkyBlend = 5.0f;
uint8_t* const* g_fieldMgr = nullptr;
uint8_t* const* g_mapTable = nullptr;

int32_t CurrentMap() {
  const uint8_t* mgr = *g_fieldMgr;
  return mgr ? g_getFieldIndex(mgr) : -1;
}

bool MapHasNoShadow(int32_t map) {
  uint8_t* table = *g_mapTable;
  if (!table || map < 0) return false;
  const uint8_t* first = At<const uint8_t*>(table, 0x10);
  const uint8_t* last = At<const uint8_t*>(table, 0x18);
  if (!first || map >= (last - first) / static_cast<ptrdiff_t>(kMapEntry)) return false;
  return first[static_cast<size_t>(map) * kMapEntry + kMapNoShadow] != 0;
}

// --- reloj -------------------------------------------------------------------

// Segundos que llevamos del minuto en curso.
std::atomic<float> g_minuteSeconds{0.0f};

void HookAddTime(int32_t days, int32_t hours, int32_t minutes, int32_t reason) {
  if (reason == kReasonWalk && g_realTime.load(std::memory_order_relaxed)) return;
  if (reason == kReasonGather && g_freeGathering.load(std::memory_order_relaxed)) return;
  g_origAddTime(days, hours, minutes, reason);
}

bool HookNormalUpdate(void* state, float dt) {
  const bool ran = g_origNormalUpdate(state, dt);
  if (!ran || !g_realTime.load(std::memory_order_relaxed)) return ran;
  if (*g_updatePaused || *g_frozen) return ran;
  // Los menús del juego son otro estado y aquí ni se llega; el de Barrel Loader
  // va encima y el juego sigue corriendo detrás.
  if (BarrelHasOptions(g_api) && g_api->IsMenuOpen()) return ran;
  if (CurrentMap() <= 0) return ran;  // en el taller no corre, como al caminar
  if (!g_getPlayer() || !(dt > 0.0f)) return ran;

  float acc = g_minuteSeconds.load(std::memory_order_relaxed) + (std::min)(dt, 0.5f);
  if (acc >= kSecondsPerMinute) {
    acc -= kSecondsPerMinute;
    // Igual que el juego cuando suma lo de caminar.
    uint8_t* ui = g_getFieldUi();
    if (ui) g_lock(ui + 0x12C);
    g_origAddTime(0, 0, 1, kReasonWalk);
    if (ui) g_unlock(ui + 0x12C);
  }
  g_minuteSeconds.store(acc, std::memory_order_relaxed);
  return ran;
}

// --- sol ---------------------------------------------------------------------

// Todo esto solo lo usa el hilo que actualiza el cielo.
struct SunState {
  void* scene = nullptr;
  void* params = nullptr;
  int32_t map = -1;
  bool read = false;      // ya se vio si el juego mueve el sol aquí
  bool eligible = false;  // el juego mueve el sol en este mapa
  float noon = 0, moon = 0;
  bool owned = false;  // la luz que hay la pusimos nosotros
  float dir[3] = {};
  float hour = -1;  // la hora que se ve; alcanza a la del juego poco a poco
} g_sun;

bool SameDir(const float* a, const float* b) {
  return std::fabs(a[0] - b[0]) < 2e-3f && std::fabs(a[1] - b[1]) < 2e-3f && std::fabs(a[2] - b[2]) < 2e-3f;
}

void ReadMapSun(uint8_t* params) {
  float yaw[4], pitch[4];
  bool sane = true;
  for (int t = 0; t < 4; ++t) {
    pitch[t] = At<float>(params, kBlocks + t * kBlockSize + kBlockPitch);
    yaw[t] = At<float>(params, kBlocks + t * kBlockSize + kBlockYaw);
    if (!(std::fabs(yaw[t]) <= 360.0f) || !(pitch[t] > 0.0f && pitch[t] <= 90.0f)) sane = false;
  }
  // 0 madrugada, 1 día, 2 tarde, 3 noche. En cuevas las 4 son iguales y en
  // interiores la noche es igual al día (es la luz del cuarto): esos no.
  const float span = sunpath::Wrap(yaw[0] - yaw[2]);
  const bool moves = sane && std::fabs(span) > 40.0f && std::fabs(sunpath::Wrap(yaw[3] - yaw[1])) > 30.0f;
  g_sun.noon = sunpath::Wrap(yaw[2] + span * 0.5f);
  g_sun.moon = yaw[3];
  if (g_sun.read && moves == g_sun.eligible) return;
  g_sun.read = true;
  g_sun.eligible = moves;
  LOG("LydieTime: mapa %d, sol %.0f/%.0f/%.0f, noche %.0f: %s", g_sun.map, yaw[0], yaw[1], yaw[2], yaw[3],
      g_sun.eligible ? "se mueve" : "fijo, como en el juego");
}

float GameHour() {
  float minute = static_cast<float>(*g_minute);
  if (g_realTime.load(std::memory_order_relaxed))
    minute += g_minuteSeconds.load(std::memory_order_relaxed) / kSecondsPerMinute;
  return static_cast<float>(*g_hour) + minute / 60.0f;
}

// Lo que pasa de golpe (una batalla, un paso de 40 minutos) se recorre en unos
// segundos en vez de brincar.
void AdvanceShownHour(float dt) {
  const float now = GameHour();
  if (g_sun.hour < 0) {
    g_sun.hour = now;
    return;
  }
  float diff = std::fmod(now - g_sun.hour + 36.0f, 24.0f) - 12.0f;
  if (std::fabs(diff) > 2.0f / 60.0f && std::fabs(diff) < 3.0f) diff *= 1.0f - std::exp(-dt / 1.2f);
  g_sun.hour = std::fmod(g_sun.hour + diff + 24.0f, 24.0f);
}

void ReleaseSun(uint8_t* scene, bool restoreLight) {
  if (!g_sun.owned) return;
  g_sun.owned = false;
  At<float>(scene, kSceneShadowFade) = MapHasNoShadow(g_sun.map) ? 1.0f : 0.0f;
  if (restoreLight) g_applySky(scene);
}

void UpdateSun(uint8_t* sky, float dt) {
  uint8_t* scene = At<uint8_t*>(sky, kSkyScene);
  uint8_t* params = scene ? At<uint8_t*>(scene, kSceneParams) : nullptr;
  if (!params) {
    g_sun.scene = nullptr;
    g_sun.owned = false;
    return;
  }
  const int32_t map = CurrentMap();
  if (scene != g_sun.scene || params != g_sun.params || map != g_sun.map) {
    g_sun = SunState{};
    g_sun.scene = scene;
    g_sun.params = params;
    g_sun.map = map;
  }
  if (map <= 0 || g_hasNoSky()) return;
  // En cada cuadro (son 8 números): así no importa si al cambiar de mapa los
  // datos llegan después que el índice.
  ReadMapSun(params);
  if (!g_sun.eligible) return;
  if (!g_movingSun.load(std::memory_order_relaxed)) {
    ReleaseSun(scene, true);
    g_sun.hour = -1;
    return;
  }

  uint8_t* lights = scene + kSceneLights;
  if (At<uint32_t>(lights, kLightCount) == 0) return;
  float light[8];
  memcpy(light, lights + kLightArray, sizeof light);

  // ¿De quién es la luz? Si no es la nuestra ni la que pondría el cielo del
  // mapa, la puso un evento: no se toca hasta que la regrese.
  float own[3];
  sunpath::Direction(At<float>(params, kCurrentBlock + kBlockYaw), At<float>(params, kCurrentBlock + kBlockPitch), own);
  const bool ours = g_sun.owned && SameDir(light, g_sun.dir);
  const bool lastOurs = !g_sun.owned && g_sun.hour >= 0 && SameDir(light, g_sun.dir);
  if (!ours && !lastOurs && !SameDir(light, own)) {
    ReleaseSun(scene, false);
    return;
  }

  AdvanceShownHour(dt);
  const sunpath::Light at = sunpath::At(g_sun.hour, g_sun.noon, g_sun.moon);
  sunpath::Direction(at.yaw, at.pitch, g_sun.dir);
  memcpy(light, g_sun.dir, sizeof g_sun.dir);
  g_setLight(lights, light, 0);
  At<float>(scene, kSceneShadowFade) = MapHasNoShadow(map) ? 1.0f : sunpath::ShadowFade(at.elevation);
  g_sun.owned = true;
}

std::atomic<float> g_skyDt{0.0f};

void HookSkyUpdate(uint8_t* sky, float dt) {
  *g_skyBlend = g_movingSun.load(std::memory_order_relaxed) ? kSkyBlend : g_origSkyBlend;
  g_skyDt.store(dt, std::memory_order_relaxed);
  g_origSkyUpdate(sky, dt);
  UpdateSun(sky, dt);
}

// --- zonas de clima ----------------------------------------------------------

struct ZoneState {
  const void* sky = nullptr;
  int32_t map = -1;
  bool settled = false;  // ya se revisó la zona al llegar al mapa
  float waited = 0;
} g_zone;

void HookZoneWeather(uint8_t* sky) {
  if (!g_steadyZones.load(std::memory_order_relaxed)) {
    g_zone = ZoneState{};
    g_origZoneWeather(sky);
    return;
  }
  const int32_t map = CurrentMap();
  if (sky != g_zone.sky || map != g_zone.map) {
    g_zone = ZoneState{};
    g_zone.sky = sky;
    g_zone.map = map;
  }
  uint8_t* player = g_getPlayer();
  if (!player) return;  // el juego tampoco hace nada

  uint8_t* area = At<uint8_t*>(player, kPlayerArea);
  if (!g_zone.settled) {
    // Al llegar a un mapa, tal cual el juego: el cielo ya sale como debe.
    g_zone.settled = area != nullptr;
    g_origZoneWeather(sky);
    return;
  }
  const bool inside = area && At<int32_t>(area, kAreaWeather) > 0;
  const bool zoneSky = sky[kSkyInZone] != 0;
  if (inside == zoneSky) {
    g_zone.waited = 0;
    g_origZoneWeather(sky);
    return;
  }
  g_zone.waited += g_skyDt.load(std::memory_order_relaxed);
  if (g_zone.waited < (inside ? kZoneEnter : kZoneLeave)) return;
  // Si el juego no cambia nada (la zona pide algo que aún no se cumple), aquí
  // se sigue preguntando en cada cuadro, como el original.
  g_origZoneWeather(sky);
}

// --- búsqueda ----------------------------------------------------------------

constexpr const char* kAddTime = "89 4C 24 08 41 55 41 56 41 57 48 83 EC 50 83 3D ?? ?? ?? ?? 00 45 8B F1";
constexpr const char* kAddTimeMinute = "44 8B 0D ?? ?? ?? ?? 45 03 CF";
constexpr const char* kAddTimeHour = "8B 05 ?? ?? ?? ?? 41 03 C0 41 03 C5 8D 48 18";
// Donde FMPlayer suma lo de caminar: ui = GetFieldUi(); Lock(ui + 0x12C); ...
// AddTime(0, h, m, 0); ... Unlock(ui + 0x12C).
constexpr const char* kWalkSite =
    "E8 ?? ?? ?? ?? 48 8B D8 48 8D 88 2C 01 00 00 E8 ?? ?? ?? ?? B8 89 88 88 88 45 33 C9 F7 EF";
constexpr size_t kWalkLock = 0x0F, kWalkAddTime = 0x34, kWalkUnlock = 0x54;
constexpr const char* kNormalUpdate = "48 89 5C 24 08 57 48 83 EC 30 48 8B 3D ?? ?? ?? ?? 48 8B 1D ?? ?? ?? ??";
constexpr const char* kNormalPaused = "38 05 ?? ?? ?? ?? 0F 85";
constexpr const char* kSkyUpdate =
    "48 8B C4 53 48 81 EC B0 00 00 00 0F 29 78 D8 48 8B D9 48 8B 49 18 0F 28 F9 48 89 68 08 48 89 70 10";
constexpr const char* kBlendTime = "F3 0F 5E 05 ?? ?? ?? ?? F3 0F 58 C1 0F 2F C6 F3 0F 11 83 1C 03 00 00";
constexpr const char* kZoneWeather =
    "40 57 48 83 EC 20 48 8B F9 E8 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 48 89 5C 24 30 48 8B 58 28";
constexpr const char* kSetLight = "0F 10 02 45 85 C0 78 17 41 8B C0 48 C1 E0 05 0F 11 44 08 18 0F 10 4A 10";
constexpr const char* kApplySky = "48 8B 81 30 05 00 00 48 85 C0 74 0B 48 8B D1 48 8B C8 E9";
// HasNoSky(): mapa actual, tabla de mapas, byte +0x38.
constexpr const char* kHasNoSky =
    "48 83 EC 28 48 8B 0D ?? ?? ?? ?? 41 83 C8 FF 48 85 C9 74 08 E8 ?? ?? ?? ?? 44 8B C0 4C 8B 0D ?? ?? ?? ?? "
    "45 85 C0 78 44";
// Al cargar un mapa: si la tabla dice "sin sombra" (+0x39), escena+0x940 = 1.
constexpr const char* kNoShadow = "80 7B 39 00 74 ?? 48 8B 47 50 C7 80 40 09 00 00 00 00 80 3F";
constexpr const char* kGetPlayer = "48 8B 05 ?? ?? ?? ?? C3";

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

bool Find(const char* what, const char* pattern, uint8_t** out) {
  size_t count = 0;
  *out = aob::FindUnique(pattern, &count);
  if (!*out) LOG("LydieTime: no se encontro %s (%zu coincidencias), no se hace nada", what, count);
  return *out != nullptr;
}

bool FindNear(const char* what, uint8_t* from, size_t len, const char* pattern, uint8_t** out) {
  *out = aob::FindIn(from, len, pattern);
  if (!*out) LOG("LydieTime: no se encontro %s, no se hace nada", what);
  return *out != nullptr;
}

template <class F>
bool Hook(const char* what, uint8_t* target, F* detour, F** original) {
  const MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(original));
  if (st != MH_OK) LOG("LydieTime: no se pudo enganchar %s (%s), no se hace nada", what, MH_StatusToString(st));
  return st == MH_OK;
}

bool Install() {
  uint8_t *addTime, *minute, *hour, *walk, *normal, *paused, *skyUpdate, *blend, *zone, *setLight, *applySky,
      *hasNoSky, *noShadow;
  if (!Find("AddTime", kAddTime, &addTime) || !FindNear("el minuto", addTime, 0x80, kAddTimeMinute, &minute) ||
      !FindNear("la hora", addTime, 0xC0, kAddTimeHour, &hour) || !Find("lo que suma caminar", kWalkSite, &walk) ||
      !Find("FMStateNormal::Update", kNormalUpdate, &normal) ||
      !FindNear("la pausa de FMStateNormal", normal, 0x80, kNormalPaused, &paused) ||
      !Find("SkyUpdate", kSkyUpdate, &skyUpdate) ||
      !FindNear("la mezcla del cielo", skyUpdate, 0x100, kBlendTime, &blend) ||
      !Find("el clima por zonas", kZoneWeather, &zone) || !Find("SetLight", kSetLight, &setLight) ||
      !Find("ApplySky", kApplySky, &applySky) || !Find("HasNoSky", kHasNoSky, &hasNoSky) ||
      !Find("los mapas sin sombra", kNoShadow, &noShadow))
    return false;

  if (walk[kWalkAddTime] != 0xE8 || aob::Rel32(walk + kWalkAddTime + 1) != addTime || walk[kWalkUnlock] != 0xE8) {
    LOG("LydieTime: lo que suma caminar no tiene la forma esperada, no se hace nada");
    return false;
  }
  uint8_t* getUi = aob::Rel32(walk + 1);
  uint8_t* getPlayer = aob::Rel32(zone + 10);
  if (aob::FindIn(getUi, 8, kGetPlayer) != getUi || aob::FindIn(getPlayer, 8, kGetPlayer) != getPlayer) {
    LOG("LydieTime: GetPlayer no tiene la forma esperada, no se hace nada");
    return false;
  }

  g_frozen = reinterpret_cast<const int32_t*>(aob::Rel32(addTime + 0x10, 1));  // cmp dword [rip], 0
  g_minute = reinterpret_cast<const int32_t*>(aob::Rel32(minute + 3));
  g_hour = reinterpret_cast<const int32_t*>(aob::Rel32(hour + 2));
  g_getFieldUi = reinterpret_cast<Getter_t>(getUi);
  g_lock = reinterpret_cast<Lock_t>(aob::Rel32(walk + kWalkLock + 1));
  g_unlock = reinterpret_cast<Lock_t>(aob::Rel32(walk + kWalkUnlock + 1));
  g_updatePaused = aob::Rel32(paused + 2);
  g_skyBlend = reinterpret_cast<float*>(aob::Rel32(blend + 4));
  g_getPlayer = reinterpret_cast<Getter_t>(getPlayer);
  g_setLight = reinterpret_cast<SetLight_t>(setLight);
  g_applySky = reinterpret_cast<ApplySky_t>(applySky);
  g_hasNoSky = reinterpret_cast<Predicate_t>(hasNoSky);
  g_fieldMgr = reinterpret_cast<uint8_t* const*>(aob::Rel32(hasNoSky + 0x07));
  g_getFieldIndex = reinterpret_cast<GetFieldIndex_t>(aob::Rel32(hasNoSky + 0x15));
  g_mapTable = reinterpret_cast<uint8_t* const*>(aob::Rel32(hasNoSky + 0x1F));

  g_origSkyBlend = *g_skyBlend;
  if (!(g_origSkyBlend > 0.1f && g_origSkyBlend < 60.0f)) {
    LOG("LydieTime: la mezcla del cielo dice %.2f s, no se hace nada", g_origSkyBlend);
    return false;
  }
  DWORD old = 0;
  if (!VirtualProtect(g_skyBlend, sizeof(float), PAGE_READWRITE, &old)) {
    LOG("LydieTime: no se pudo escribir la mezcla del cielo, no se hace nada");
    return false;
  }

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("LydieTime: MH_Initialize fallo (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  bool ok = Hook("AddTime", addTime, &HookAddTime, &g_origAddTime) &&
            Hook("FMStateNormal::Update", normal, &HookNormalUpdate, &g_origNormalUpdate) &&
            Hook("SkyUpdate", skyUpdate, &HookSkyUpdate, &g_origSkyUpdate) &&
            Hook("el clima por zonas", zone, &HookZoneWeather, &g_origZoneWeather);
  if (ok) {
    const MH_STATUS st = MH_EnableHook(MH_ALL_HOOKS);
    if (st != MH_OK) {
      LOG("LydieTime: no se pudieron prender los enganches (%s), no se hace nada", MH_StatusToString(st));
      ok = false;
    }
  }
  if (!ok) {
    MH_DisableHook(MH_ALL_HOOKS);  // cada plugin trae su propio MinHook: solo son los nuestros
    for (uint8_t* p : {addTime, normal, skyUpdate, zone}) MH_RemoveHook(p);
    return false;
  }
  LOG("LydieTime: listo (AddTime exe+0x%llX, cielo exe+0x%llX, reloj %s, recoleccion %s, sol %s, zonas %s)",
      static_cast<unsigned long long>(Rva(addTime)), static_cast<unsigned long long>(Rva(skyUpdate)),
      g_realTime ? "en tiempo real" : "original", g_freeGathering ? "gratis" : "original",
      g_movingSun ? "se mueve" : "original", g_steadyZones ? "estables" : "original");
  return true;
}

// --- opciones ----------------------------------------------------------------

struct Choice {
  std::atomic<bool>* on;
  const wchar_t* key;
  const char* label;
  const char* help;
  const char* labels[2];
  const wchar_t* values[2];
};

// Índice 0 = como en Lydie & Suelle, 1 = como en Firis.
Choice g_choices[] = {
    {&g_realTime, L"Clock", "Clock", "Real time: 1 minute every half second while you explore. Walking costs nothing.",
     {"Real time", "Original"}, {L"RealTime", L"Original"}},
    {&g_freeGathering, L"Gathering", "Gathering time", "Free: gathering takes no time. Original: 30 minutes each.",
     {"Free", "Original"}, {L"Free", L"Original"}},
    {&g_movingSun, L"Sun", "Sun and shadows", "Moving: sun, moon and shadows move all day. The sky changes slowly.",
     {"Moving", "Original"}, {L"Moving", L"Original"}},
    {&g_steadyZones, L"WeatherZones", "Weather zones", "Steady: the sky does not flip when you step on a zone's edge.",
     {"Steady", "Original"}, {L"Steady", L"Original"}},
};

void OnChange(int32_t value, void* user) {
  const auto* c = static_cast<const Choice*>(user);
  if (value < 0 || value > 1) return;
  c->on->store(value == 0, std::memory_order_relaxed);
  LOG("LydieTime: %s = %s", c->label, c->labels[value]);
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api))
    api->SetPluginDescription("LydieTime",
                              "Time works like in Atelier Lydie & Suelle: the clock runs in real time, the sun and "
                              "the shadows move with it, and gathering is free.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  if (GetPrivateProfileIntW(L"LydieTime", L"Enabled", 1, ini.c_str()) == 0) {
    LOG("LydieTime: apagado en el ini");
    return;
  }
  for (Choice& c : g_choices) {
    wchar_t buf[32] = {};
    GetPrivateProfileStringW(L"LydieTime", c.key, c.values[0], buf, 32, ini.c_str());
    c.on->store(_wcsicmp(buf, c.values[1]) != 0);
  }

  // Se engancha todo aunque algo esté en Original, para poder cambiarlo desde el menú.
  if (!Install()) return;

  if (BarrelHasOptions(api)) {
    for (Choice& c : g_choices) {
      BarrelOption o{};
      o.size = sizeof o;
      o.type = BARREL_OPTION_CHOICE;
      o.plugin = "LydieTime";
      o.section = L"LydieTime";
      o.key = c.key;
      o.label = c.label;
      o.help = c.help;
      o.value = c.on->load() ? 0 : 1;
      o.choiceLabels = c.labels;
      o.choiceValues = c.values;
      o.choiceCount = 2;
      o.onChange = &OnChange;
      o.user = &c;
      api->AddOption(&o);
    }
  }
}
