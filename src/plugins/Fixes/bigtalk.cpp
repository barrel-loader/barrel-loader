// Hablar con personajes grandes, como las vacas del rancho de Faave Hills.
//
// Los datos de Firis dicen que las vacas hablan (talk="1", mensaje con su
// mugido), pero el juego nunca deja: para hablar pide estar a menos de 100 cm
// del centro del personaje, y la colisión de la vaca mide 104 (Radius en
// Chara.xml), así que no deja acercarse tanto. Ningún otro personaje que habla
// pasa de 70.
//
// Lydie & Suelle trae la misma revisión con un cambio: al límite le suma lo
// que el tamaño de la colisión del personaje pase de 50. Esto hace lo mismo en
// Firis, con las mismas piezas que usa Lydie:
//   - La revisión de distancia y ángulo para hablar (la llaman el botón de
//     acción y el aviso del botón). Lee el límite de una constante; aquí se
//     cambia esa lectura para que tome un número propio, que se pone justo
//     antes de cada llamada.
//   - El objeto de colisión del personaje en +0x20 (el mismo que en Lydie) y
//     la función que da su tamaño ([+0x20]+8, la misma que en Lydie).
// Con eso también hablan las dos vacas de Wilderness. Unos pocos personajes de
// colisión 55-70 se pueden hablar un poco más de lejos, igual que en Lydie.
//
// Al hablar, Firis gira al personaje hacia ti, le mueve el cuello y le pone su
// animación 1; la vaca no la tiene y cae a la pose base (cola estirada, las
// acostadas se paran). En Lydie las vacas no giran ni cambian de animación.
// El estado de plática ya trae cómo saltarse todo eso: un byte (+0xAD) que
// nace en 1 y que el juego baja cuando el modelo del personaje está oculto;
// con él en 0 no hay animación, ni cuello, ni giro, y la plática sigue igual.
// Aquí se baja también para los personajes que el juego nunca dejaba hablar
// (colisión de 100 o más: solo las vacas). Los demás giran como siempre.
#include "bigtalk.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#include "aob.h"

namespace bigtalk {
namespace {

using Byte = uint8_t;

template <typename T>
T At(const void* p, size_t off) {
  T v;
  memcpy(&v, static_cast<const Byte*>(p) + off, sizeof v);
  return v;
}

// Lo que Lydie le perdona a un personaje grande (cm, el mismo número que Lydie).
constexpr float kSmall = 50.0f;
// Tope de cordura del tamaño; el monstruo más grande de Chara.xml mide 360.
constexpr float kMaxSize = 1000.0f;

struct Game {
  // Revisión para hablar: (personaje, jugador, tipo de acción, solo aviso).
  bool (*check)(Byte* npc, Byte* player, int kind, bool quiet);
  // El disp32 del `movss xmm1, [rip+límite]` dentro de la revisión.
  Byte* limitDisp;
  // Tamaño de la colisión: (cuerpo, salida vec4) -> salida.
  float* (*size)(Byte* body, float* out);
  // Entrada del estado de plática (FMStateTalk y derivados): (estado).
  void (*enter)(Byte* state);
} g{};

// Estado de plática: personaje en +0x30; +0xAD = girar y animar al personaje.
constexpr size_t kTalkNpc = 0x30, kTalkTurn = 0xAD;

decltype(Game::check) g_orig = nullptr;
decltype(Game::enter) g_origEnter = nullptr;
float g_base = 100.0f;    // el límite del juego, leído de su constante
float* g_limit = nullptr; // el número propio, cerca del exe
std::atomic<bool> g_on{false};
LogFn g_log = nullptr;

// Tamaños ya apuntados en el registro (una vez cada uno).
int g_logged[8] = {};
int g_nLogged = 0;

// Una página a menos de 2 GB del exe, para que la lea un disp32.
float* AllocNear(Byte* close) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  const uintptr_t gran = si.dwAllocationGranularity;
  const uintptr_t base = reinterpret_cast<uintptr_t>(close) & ~(gran - 1);
  const uintptr_t span = 0x70000000;
  for (uintptr_t d = gran; d < span; d += gran) {
    for (const uintptr_t at : {base - d, base + d}) {
      MEMORY_BASIC_INFORMATION mbi;
      if (!VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_FREE) continue;
      if (void* p = VirtualAlloc(reinterpret_cast<void*>(at), si.dwPageSize, MEM_RESERVE | MEM_COMMIT,
                                 PAGE_READWRITE))
        return static_cast<float*>(p);
    }
  }
  return nullptr;
}

bool WriteDisp(Byte* at, int32_t disp) {
  DWORD old;
  if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(at, &disp, 4);
  VirtualProtect(at, 4, old, &old);
  FlushInstructionCache(GetCurrentProcess(), at, 4);
  return true;
}

// Tamaño de la colisión del personaje, como Lydie: 0 si no tiene.
float Size(const Byte* npc) {
  const Byte* shape = At<const Byte*>(npc, 0x20);
  if (!shape) return 0.0f;
  Byte* body = At<Byte*>(shape, 8);
  if (!body || !At<const Byte*>(body, 0x58)) return 0.0f;
  alignas(16) float out[4] = {};
  g.size(body, out);
  const float r = out[0];
  return std::isfinite(r) && r > 0.0f && r < kMaxSize ? r : 0.0f;
}

void Note(float r, float limit) {
  if (!g_log) return;
  const int key = static_cast<int>(r);
  for (int i = 0; i < g_nLogged; ++i)
    if (g_logged[i] == key) return;
  if (g_nLogged < 8) g_logged[g_nLogged++] = key;
  g_log("Fixes: personaje de colisión %.0f: se puede hablar a menos de %.0f cm (el juego pide %.0f)", r,
        limit, g_base);
}

// Plática con un personaje que el juego nunca dejaba hablar: sin girarlo ni
// cambiarle la animación, como en Lydie.
void HkEnter(Byte* state) {
  if (g_on.load(std::memory_order_relaxed) && state) {
    const Byte* npc = At<const Byte*>(state, kTalkNpc);
    if (npc && Size(npc) >= g_base) state[kTalkTurn] = 0;
  }
  g_origEnter(state);
}

bool HkCheck(Byte* npc, Byte* player, int kind, bool quiet) {
  float limit = g_base;
  if (g_on.load(std::memory_order_relaxed) && npc) {
    const float r = Size(npc);
    if (r > kSmall) {
      limit += r - kSmall;
      Note(r, limit);
    }
  }
  *g_limit = limit;
  return g_orig(npc, player, kind, quiet);
}

}  // namespace

bool Find() {
  // Revisión para hablar con un personaje.
  Byte* check = aob::FindUnique(
      "48 8B C4 55 57 41 54 41 55 41 56 48 81 EC E0 00 00 00 48 89 58 08 4C 8D 2D ?? ?? ?? ?? "
      "48 89 70 10 48 8B FA 48 8B 52 10 40 32 ED");
  if (!check) return false;
  // Dentro: distancia horizontal (raíz) contra el límite; luego el modelo visible.
  Byte* dist = aob::FindIn(check, 0x200,
                           "E8 ?? ?? ?? ?? F3 0F 10 0D ?? ?? ?? ?? 0F 2F C8 0F 86 ?? ?? ?? ?? "
                           "48 8B 43 08 48 63 48 04 80 BC 19 00 02 00 00 00");
  // Tamaño de la colisión: cuerpo -> forma (+0x58) -> tamaño según el tipo de forma.
  Byte* size = aob::FindUnique("40 53 48 83 EC 20 48 8B 49 58 48 8B DA E8 ?? ?? ?? ?? 48 8B C3 48 83 C4 20 5B C3");
  // Entrada del estado de plática: pone su id (0x31) y, ya dentro, revisa el
  // byte de girar y animar (`cmp [rsi+0xAD], dil`).
  Byte* enter = aob::FindUnique(
      "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 40 BB 31 00 00 00 33 FF 89 59 0C 48 8B F1");
  if (!dist || !size || !enter) return false;
  if (!aob::FindIn(enter, 0x200, "40 38 BE AD 00 00 00 74")) return false;
  Byte* inner = aob::Rel32(size + 14);
  if (!aob::FindIn(inner, 6 + 18, "40 53 48 83 EC 20 C7 42 0C 00 00 00 00 4C 8D 05 ?? ?? ?? ?? 0F B6 41 5A"))
    return false;
  const float base = *reinterpret_cast<const float*>(aob::Rel32(dist + 9));
  if (!(base > 10.0f && base < 1000.0f)) return false;

  g.check = reinterpret_cast<decltype(g.check)>(check);
  g.limitDisp = dist + 9;
  g.size = reinterpret_cast<decltype(g.size)>(size);
  g.enter = reinterpret_cast<decltype(g.enter)>(enter);
  g_base = base;
  return true;
}

bool Install(bool on, LogFn log) {
  if (!g.check) return false;
  g_log = log;
  g_on = on;
  if (!g_limit) g_limit = AllocNear(g.limitDisp);
  if (!g_limit) return false;
  *g_limit = g_base;
  const intptr_t disp = reinterpret_cast<Byte*>(g_limit) - (g.limitDisp + 4);
  if (disp != static_cast<int32_t>(disp)) return false;
  void* const at = reinterpret_cast<void*>(g.check);
  void* const enter = reinterpret_cast<void*>(g.enter);
  if (MH_CreateHook(enter, reinterpret_cast<void*>(&HkEnter), reinterpret_cast<void**>(&g_origEnter)) != MH_OK)
    return false;
  if (MH_EnableHook(enter) != MH_OK) {
    MH_RemoveHook(enter);
    return false;
  }
  if (MH_CreateHook(at, reinterpret_cast<void*>(&HkCheck), reinterpret_cast<void**>(&g_orig)) != MH_OK) {
    MH_DisableHook(enter);
    MH_RemoveHook(enter);
    return false;
  }
  // Primero el gancho y luego la lectura: así el número propio siempre lo pone él.
  if (MH_EnableHook(at) != MH_OK || !WriteDisp(g.limitDisp, static_cast<int32_t>(disp))) {
    MH_DisableHook(at);
    MH_RemoveHook(at);
    MH_DisableHook(enter);
    MH_RemoveHook(enter);
    return false;
  }
  return true;
}

void Enable(bool on) { g_on = on; }

}  // namespace bigtalk
