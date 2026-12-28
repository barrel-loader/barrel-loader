// Cursor del mapa del mundo de Atelier Sophie DX: igual de rápido con cualquier
// FPS, como a 60.
//
// Qué hace el juego (exe A17, RVAs solo de referencia; todo se busca por AOB):
//   La función del cursor (exe+0x3F2C00, (self, dt en segundos)) arma cada
//   cuadro un vector de movimiento y lo suma a la posición (self+0x20):
//   - Palanca: palanca * S * dt * 60, con S = 30 (global exe+0xED7D64). Esto
//     ya está bien: por segundo da lo mismo con cualquier FPS.
//   - Ratón (solo si la palanca está quieta): delta * 0.0625 * S * dt * 60. El
//     delta es lX/lY de DirectInput (GetDeviceState una vez por cuadro), que
//     ya es todo lo que se movió en ese cuadro. Al multiplicarlo otra vez por
//     dt, a 30 FPS el cursor va al doble que a 60 y a 200 FPS a menos de un
//     tercio. Es el mismo error que la cámara con ratón de Firis (FrameLimit).
//   - Flechas/cruceta (botones 0x0C-0x0F): esa componente se vuelve +-S, sin
//     dt: 30 unidades por cuadro, así que van más rápido con más FPS.
//   - Sin nada apretado, el impulso que queda (self+0xFC, 0.99 del último
//     movimiento) se frena x0.7 por cuadro (global exe+0xED7DAC): a más FPS
//     frena antes.
//   Y el estado normal del mapa (exe+0x3F11B0, (self, dt)) pasa al cursor
//   libre cuando delta * 0.0625 > 0.5 (global exe+0xED21E0): 8 pixeles por
//   cuadro, o sea que a 200 FPS hay que mover el ratón 3 veces más rápido que
//   a 60 para que el cursor despierte.
//
// Qué se hace: esas cuatro constantes se leen con movss xmm, [rip+x]. Se
// cambia el desplazamiento de esas instrucciones (solo las del ratón, las
// flechas, el frenado y el umbral; la de la palanca no) para que lean de unos
// float nuestros, en memoria a menos de 2 GB del exe. Un gancho al inicio de
// cada una de las dos funciones los calcula con el dt de ese cuadro, en el
// mismo hilo, justo antes de que el juego los lea:
//   flechas = S * 60 * dt         (S por cuadro a 60 FPS, igual que la palanca)
//   ratón   = S / (60 * dt)       (delta * 0.0625 * S por cuadro: el delta ya
//                                  trae el tiempo del cuadro)
//   frenado = 0.7 ^ (60 * dt)     (lo mismo por segundo que a 60 FPS)
//   umbral  = 0.5 * 60 * dt       (480 pixeles por segundo, como a 60 FPS)
// Apagado, o con un dt raro (<= 0.5 ms o >= 250 ms), valen lo mismo que las
// constantes del juego: queda exactamente como siempre. Las constantes se
// vuelven a leer cada vez, por si algo las cambia.
//
// Firis y Lydie & Suelle no tienen este mapa (ni WMStateNormal): ahí no se
// encuentra nada y no se toca nada.
#include "mapcursor.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "aob.h"

namespace mapcursor {
namespace {

using Log_t = void (*)(const char*, ...);
Log_t g_log = nullptr;
#define LOG(...) g_log(__VA_ARGS__)

uint8_t* g_base = nullptr;
unsigned long long Rva(const void* p) {
  return static_cast<unsigned long long>(static_cast<const uint8_t*>(p) - g_base);
}

std::atomic<bool> g_on{true};
uint8_t* g_fn = nullptr;        // función del cursor
uint8_t* g_normalFn = nullptr;  // estado normal del mapa (umbral del ratón)

// Los valores que leen las instrucciones cambiadas (cerca del exe).
struct Values {
  float arrows;
  float mouse;
  float decay;
  float threshold;
};
Values* g_v = nullptr;

// Las constantes del juego (siguen en su lugar; se leen cada vez).
const float* g_speed = nullptr;      // S = 30
const float* g_decay = nullptr;      // 0.7
const float* g_threshold = nullptr;  // 0.5

constexpr float kRefFps = 60.0f;

bool GoodDt(float dt) { return g_on.load(std::memory_order_relaxed) && dt > 0.0005f && dt < 0.25f; }

// Los cuatro valores para un cuadro de `dt` segundos.
void Update(float dt) {
  const float s = *g_speed, d = *g_decay, t = g_threshold ? *g_threshold : 0.0f;
  if (GoodDt(dt)) {
    g_v->arrows = s * kRefFps * dt;
    g_v->mouse = s / (kRefFps * dt);
    g_v->decay = std::pow(d, kRefFps * dt);
    g_v->threshold = t * kRefFps * dt;
  } else {
    g_v->arrows = g_v->mouse = s;
    g_v->decay = d;
    g_v->threshold = t;
  }
}

using Cursor_t = uint8_t (*)(void* self, float dt);
using Normal_t = uint8_t (*)(void* self, float dt);
Cursor_t oCursor = nullptr;
Normal_t oNormal = nullptr;

uint8_t HkCursor(void* self, float dt) {
  Update(dt);
  return oCursor(self, dt);
}

uint8_t HkNormal(void* self, float dt) {
  Update(dt);
  return oNormal(self, dt);
}

// Inicio de la función que contiene `p` (tabla de excepciones del exe,
// siguiendo los fragmentos encadenados).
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

// Fin del fragmento de código que contiene `p` (para no buscar de más).
uint8_t* FragmentEnd(uint8_t* p) {
  DWORD64 base = 0;
  PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(p), &base, nullptr);
  return rf ? reinterpret_cast<uint8_t*>(base + rf->EndAddress) : nullptr;
}

// Memoria de lectura/escritura a menos de 2 GB por debajo del exe.
void* AllocNear(uint8_t* base, size_t size) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  const uintptr_t gran = si.dwAllocationGranularity;
  const uintptr_t start = reinterpret_cast<uintptr_t>(base) & ~(gran - 1);
  const uintptr_t lowest = start > 0x70000000 ? start - 0x70000000 : gran;
  for (uintptr_t p = start - gran; p >= lowest; p -= gran) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof mbi)) break;
    if (mbi.State != MEM_FREE) {
      // Saltar todo lo ocupado de una vez.
      const uintptr_t alloc = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
      if (alloc && alloc < p) p = alloc & ~(gran - 1);
      continue;
    }
    if (void* r = VirtualAlloc(reinterpret_cast<void*>(p), size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return r;
  }
  return nullptr;
}

// Un movss xmmN, [rip+disp32] (F3 [41/44/45] 0F 10 modrm) en `at`.
struct Load {
  uint8_t* at = nullptr;
  uint8_t* disp = nullptr;  // los 4 bytes del desplazamiento
  int reg = -1;             // xmm destino
  const float* target() const { return reinterpret_cast<const float*>(aob::Rel32(disp)); }
};

bool DecodeLoad(uint8_t* p, Load* out) {
  if (p[0] != 0xF3) return false;
  int i = 1, rex = 0;
  if ((p[1] & 0xF0) == 0x40) {
    rex = p[1];
    i = 2;
  }
  if (p[i] != 0x0F || p[i + 1] != 0x10) return false;
  const uint8_t modrm = p[i + 2];
  if ((modrm & 0xC7) != 0x05) return false;  // mod 00, rm 101 = [rip+disp32]
  out->at = p;
  out->disp = p + i + 3;
  out->reg = ((modrm >> 3) & 7) | ((rex & 4) ? 8 : 0);
  return true;
}

bool PointLoadAt(const Load& l, const float* to) {
  const intptr_t d = reinterpret_cast<const uint8_t*>(to) - (l.disp + 4);
  if (d < INT32_MIN || d > INT32_MAX) return false;
  const int32_t v = static_cast<int32_t>(d);
  DWORD old;
  if (!VirtualProtect(l.disp, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
  std::memcpy(l.disp, &v, 4);
  VirtualProtect(l.disp, 4, old, &old);
  FlushInstructionCache(GetCurrentProcess(), l.disp, 4);
  return true;
}

bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) {
    LOG("Fixes: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
    return false;
  }
  return true;
}

}  // namespace

bool Install(void (*log)(const char*, ...), bool on) {
  g_log = log;
  g_on = on;
  g_base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));

  // Palanca: movss xmm9,[S] / movss xmm12,[-0] / movss [rsp+30],xmm0 /
  // xorps xmm1,xmm12 / movss [rsp+38],xmm1 / movaps xmm0,xmm9 /
  // movups xmm7,[rsp+30] / mulss xmm0,xmm11 (dt) / mulss xmm0,[60]
  uint8_t* stick = aob::FindUnique(
      "F3 44 0F 10 0D ?? ?? ?? ?? F3 44 0F 10 25 ?? ?? ?? ?? F3 0F 11 44 24 30 41 0F 57 CC F3 0F 11 4C 24 38 "
      "41 0F 28 C1 0F 10 7C 24 30 F3 41 0F 59 C3 F3 0F 59 05");
  if (!stick) {
    LOG("Fixes: no encontré el cursor del mapa del mundo (solo existe en Sophie); no se toca");
    return false;
  }
  Load speed;
  if (!DecodeLoad(stick, &speed) || speed.reg != 9) return false;
  g_speed = speed.target();
  uint8_t* fn = FunctionStart(stick);
  // Inicio: ... cmp byte [rcx+F8],0 / mov rbx,rcx / movaps [rsp+..],xmm11 / movaps xmm11,xmm1 (dt)
  if (!fn || stick - fn > 0x200 || !aob::FindIn(fn, 0x30, "44 0F 28 D9")) {
    LOG("Fixes: el cursor del mapa en exe+0x%llX no tiene el inicio esperado; no se toca", Rva(stick));
    return false;
  }
  uint8_t* end = fn + 0x800;

  // Ratón: movaps xmm3,xmm11 (dt) / lea r8,[rbp+..] / lea rdx,[rbp+..] /
  // call delta / mov eax,[rbp+..] / mov edx,[rbp+..] / movss xmm9,[S] /
  // movss xmm0,[0.0625] / mulss xmm9,xmm11
  uint8_t* mouse = aob::FindIn(stick, static_cast<size_t>(end - stick),
                               "41 0F 28 DB 4C 8D 45 ?? 48 8D 55 ?? E8 ?? ?? ?? ?? 8B 45 ?? 8B 55 ?? "
                               "F3 44 0F 10 0D ?? ?? ?? ?? F3 0F 10 05 ?? ?? ?? ?? F3 45 0F 59 CB");
  Load mouseLoad;
  if (!mouse || !DecodeLoad(mouse + 23, &mouseLoad) || mouseLoad.target() != g_speed) {
    LOG("Fixes: no encontré la parte del ratón del cursor del mapa; no se toca");
    return false;
  }
  uint8_t* mouseDelta = aob::Rel32(mouse + 13);

  // Flechas: las demás cargas de S en la función, que no van a xmm9 (la palanca
  // y el ratón la cargan en xmm9 y la multiplican por dt). Son 4.
  Load arrows[4];
  int nArrows = 0, nOther = 0;
  for (uint8_t* p = fn; p + 9 < end; ++p) {
    Load l;
    if (!DecodeLoad(p, &l) || l.target() != g_speed) continue;
    if (l.reg == 9) {
      ++nOther;
    } else if (nArrows < 4) {
      arrows[nArrows++] = l;
    } else {
      ++nArrows;
    }
  }
  if (nArrows != 4 || nOther != 2) {
    LOG("Fixes: el cursor del mapa lee la velocidad %d+%d veces (se esperaban 4 de flechas y 2 de palanca/ratón); "
        "no se toca",
        nArrows, nOther);
    return false;
  }

  // Frenado: movss xmm0,[0.7] / movaps xmm3,xmm0 / movaps xmm4,xmm0 /
  // mulss xmm4,[rbx+100] / movaps xmm2,xmm0 / mulss xmm3,[rbx+FC]
  uint8_t* decay = aob::FindIn(stick, static_cast<size_t>(end - stick),
                               "F3 0F 10 05 ?? ?? ?? ?? 0F 28 D8 0F 28 E0 F3 0F 59 A3 ?? ?? 00 00 0F 28 D0 F3 0F 59 9B");
  Load decayLoad;
  if (!decay || !DecodeLoad(decay, &decayLoad)) {
    LOG("Fixes: no encontré el frenado del cursor del mapa; no se toca");
    return false;
  }
  g_decay = decayLoad.target();

  // Umbral del estado normal: movaps xmm3,xmm7 (dt) / lea r8,[rsp+..] /
  // lea rdx,[rsp+..] / call delta / mov eax,[rsp+..] / mov edx,[rsp+..] /
  // movss xmm1,[0.5] / movd xmm3,eax / movd xmm2,edx / cvtdq2ps x2
  uint8_t* normalFn = nullptr;
  Load thrLoad;
  for (uint8_t* at : aob::FindAll("0F 28 DF 4C 8D 44 24 ?? 48 8D 54 24 ?? E8 ?? ?? ?? ?? 8B 44 24 ?? 8B 54 24 ?? "
                                  "F3 0F 10 0D ?? ?? ?? ?? 66 0F 6E D8 66 0F 6E D2 0F 5B D2 0F 5B DB")) {
    if (aob::Rel32(at + 14) != mouseDelta || !DecodeLoad(at + 26, &thrLoad)) continue;
    uint8_t* f = FunctionStart(at);
    // Inicio: sub rsp,48 / movaps [rsp+30],xmm7 / movaps xmm7,xmm1 (dt)
    if (f && at - f < 0x200 && aob::FindIn(f, 0x10, "0F 28 F9")) {
      normalFn = f;
      break;
    }
  }
  if (normalFn) g_threshold = thrLoad.target();

  void* mem = AllocNear(g_base, sizeof(Values));
  if (!mem) {
    LOG("Fixes: no hubo memoria cerca del exe para el cursor del mapa; no se toca");
    return false;
  }
  g_v = static_cast<Values*>(mem);
  Update(0.0f);  // las constantes del juego tal cual

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("Fixes: MH_Initialize falló (%s); el cursor del mapa queda igual", MH_StatusToString(mh));
    return false;
  }
  if (!Hook(fn, reinterpret_cast<void*>(&HkCursor), reinterpret_cast<void**>(&oCursor), "el cursor del mapa"))
    return false;
  g_fn = fn;

  // Las constantes ya están copiadas: cambiar las lecturas no cambia nada
  // hasta que el gancho ponga otros valores.
  bool ok = PointLoadAt(mouseLoad, &g_v->mouse) && PointLoadAt(decayLoad, &g_v->decay);
  for (const Load& l : arrows) ok = PointLoadAt(l, &g_v->arrows) && ok;
  if (!ok) LOG("Fixes: no se pudo cambiar alguna lectura del cursor del mapa");

  if (normalFn &&
      Hook(normalFn, reinterpret_cast<void*>(&HkNormal), reinterpret_cast<void**>(&oNormal), "el estado normal del mapa")) {
    g_normalFn = normalFn;
    if (!PointLoadAt(thrLoad, &g_v->threshold)) LOG("Fixes: no se pudo cambiar el umbral del ratón del mapa");
  } else if (!normalFn) {
    LOG("Fixes: no encontré el umbral del ratón del mapa; el resto del arreglo sí va");
  }

  LOG("Fixes: cursor del mapa del mundo en exe+0x%llX (velocidad %g en exe+0x%llX, frenado %g, ratón exe+0x%llX, "
      "flechas exe+0x%llX/%llX/%llX/%llX, estado normal exe+0x%llX): %s",
      Rva(fn), *g_speed, Rva(g_speed), *g_decay, Rva(mouseLoad.at), Rva(arrows[0].at), Rva(arrows[1].at),
      Rva(arrows[2].at), Rva(arrows[3].at), normalFn ? Rva(normalFn) : 0ull,
      on ? "igual que a 60 FPS con cualquier FPS" : "apagado (como en el juego)");
  return true;
}

void Enable(bool on) { g_on = on; }

}  // namespace mapcursor
