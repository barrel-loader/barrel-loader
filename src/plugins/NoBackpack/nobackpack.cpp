// NoBackpack — Firis sin su mochila gigante, como en el prólogo (cosmético).
//
// Cómo decide el juego si sale la mochila:
//   La mochila no es otro personaje: es una "parte" del modelo de Firis. El
//   paquete PC20x_MODEL trae el cuerpo (PC20A_MODEL_default.g1m) y la mochila
//   como pieza aparte (PC20A_MODEL_P_PC20A_OBJ_09_BACKPACK.g1m). Al cargar un
//   modelo (EXModelBase), el motor arma un vector de partes de 0x28 bytes:
//     +0x00 submodelo, +0x08 nombre del .g1m, +0x10 visible (byte),
//     +0x11..0x13 relleno, +0x14 máscara, +0x18 índice
//   y todas nacen con visible = 1. El render, las sombras y la animación de
//   las partes se saltan las que tienen visible = 0, así que con ese byte en
//   0 la pieza desaparece entera y el cuerpo queda como en el prólogo.
//
//   Quién escribe ese byte en la mochila:
//   1. El cargador genérico del modelo (campo, eventos, batalla): 1.
//   2. Al crear a Firis en el campo: busca la parte con "BACKPACK" en el
//      nombre y pone visible = flag de evento 7 (EVENT_FLAG_ENABLE_BACKPACK,
//      apagado en el prólogo de Ertona, se prende al salir al mundo).
//   3. Un comando de los scripts de evento que la prende o apaga.
//   4. Los setters genéricos de partes por índice (métodos virtuales).
//
// Qué hace el plugin (nunca toca el flag de evento ni nada del save):
//   El valor que quiere el juego se guarda en el relleno de la parte (+0x11)
//   y, mientras la opción está prendida, visible (+0x10) queda en 0. Así se
//   puede prender y apagar en vivo: al apagarla, visible vuelve a +0x11.
//   - Cargador (1): al terminar, anota las mochilas del modelo (+0x11 = 1).
//   - Escritores por nombre (2 y 3): sus 5 bytes `test r,r; setne al` se
//     cambian por un `call` a un stub que calcula el mismo valor, lo guarda
//     en +0x11 y devuelve 0 si la opción está prendida.
//   - Setters por índice (4): enganchados; mismo trato para la mochila.
//   - Descarga del modelo (EXModelBase slot 1, la llama también el
//     destructor): se olvidan sus mochilas.
//
// Todo se busca con patrones AOB y se valida (el string "BACKPACK" incluido);
// si algo no cuadra no se aplica nada y el juego queda como siempre.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"
#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

constexpr size_t kPartSize = 0x28;
constexpr size_t kPartName = 0x08;
constexpr size_t kPartVisible = 0x10;
constexpr size_t kPartWanted = 0x11;  // relleno: lo que quiere el juego
constexpr size_t kPartMagic = 0x12;   // relleno: marca nuestra
constexpr uint8_t kMagic = 0xB4;
constexpr size_t kMaxParts = 64;  // un modelo trae 1-3; más es basura

std::atomic<bool> g_enabled{true};
volatile uint8_t* g_stubFlag = nullptr;  // copia del flag que leen los stubs

bool IsBackpack(const char* name) {
  return name && strstr(name, "_P_") && strstr(name, "BACKPACK");
}

// Lee el nombre de una parte sin tronar si el puntero no sirve.
const char* PartName(const uint8_t* part) {
  __try {
    const char* name = *reinterpret_cast<const char* const*>(part + kPartName);
    if (!name) return nullptr;
    volatile char probe = name[0];  // que se pueda leer
    (void)probe;
    return name;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

// El juego acaba de escribir visible: se guarda como "lo que quiere" y, si
// la opción está prendida, se esconde.
void Sync(uint8_t* part) {
  __try {
    part[kPartWanted] = part[kPartVisible] ? 1 : 0;
    if (g_enabled.load(std::memory_order_relaxed)) part[kPartVisible] = 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
  }
}

// --- registro de mochilas vivas -----------------------------------------------
// Solo para aplicar el cambio de la opción a los modelos ya cargados.

struct Tracked {
  uint8_t* model;  // EXModelBase*
  uint8_t* part;
  const char* name;
};

SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<Tracked> g_tracked;
std::atomic<int> g_seen{0};

bool StillOurs(const Tracked& t) {
  __try {
    return *reinterpret_cast<const char* const*>(t.part + kPartName) == t.name && t.part[kPartMagic] == kMagic;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

void Forget(uint8_t* model) {
  AcquireSRWLockExclusive(&g_lock);
  std::erase_if(g_tracked, [model](const Tracked& t) { return t.model == model; });
  ReleaseSRWLockExclusive(&g_lock);
}

bool IsTracked(uint8_t* part) {
  for (const Tracked& t : g_tracked)
    if (t.part == part) return true;
  return false;
}

// Después de Load: anota las mochilas nuevas del modelo.
void Track(uint8_t* model) {
  uint8_t* begin = nullptr;
  uint8_t* end = nullptr;
  __try {
    begin = *reinterpret_cast<uint8_t**>(model + 0x28);
    end = *reinterpret_cast<uint8_t**>(model + 0x30);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return;
  }
  if (!begin || end <= begin) return;
  const size_t bytes = static_cast<size_t>(end - begin);
  if (bytes % kPartSize || bytes / kPartSize > kMaxParts) return;

  AcquireSRWLockExclusive(&g_lock);
  // Si el modelo se recargó con otro vector, lo viejo ya no sirve.
  std::erase_if(g_tracked, [&](const Tracked& t) { return t.model == model && (t.part < begin || t.part >= end); });
  for (uint8_t* p = begin; p < end; p += kPartSize) {
    const char* name = PartName(p);
    if (!IsBackpack(name) || IsTracked(p)) continue;  // ya anotada: se respeta +0x11
    __try {
      p[kPartWanted] = p[kPartVisible] ? 1 : 0;
      p[kPartMagic] = kMagic;
      if (g_enabled.load(std::memory_order_relaxed)) p[kPartVisible] = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
      continue;
    }
    g_tracked.push_back({model, p, name});
    const int n = g_seen.fetch_add(1, std::memory_order_relaxed) + 1;
    if (n <= 3) LOG("NoBackpack: mochila en un modelo cargado (%s)", name);
    else if (n == 4) LOG("NoBackpack: (ya no se anotan más)");
  }
  ReleaseSRWLockExclusive(&g_lock);
}

void Apply(bool enabled) {
  g_enabled.store(enabled, std::memory_order_relaxed);
  if (g_stubFlag) *g_stubFlag = enabled ? 1 : 0;
  int n = 0;
  AcquireSRWLockExclusive(&g_lock);
  std::erase_if(g_tracked, [](const Tracked& t) { return !StillOurs(t); });
  for (const Tracked& t : g_tracked) {
    __try {
      t.part[kPartVisible] = enabled ? 0 : t.part[kPartWanted];
      ++n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
  }
  ReleaseSRWLockExclusive(&g_lock);
  LOG("NoBackpack: %s (%d mochila(s) cargada(s) actualizada(s))", enabled ? "ON" : "OFF", n);
}

void OnChange(int32_t value, void*) { Apply(value != 0); }

// --- 1. EXModelBase::Load(this, Resource*) y slot 1 (descarga) ----------------
using Load_t = void (*)(uint8_t* model, void* res);
Load_t g_origLoad = nullptr;
void HookLoad(uint8_t* model, void* res) {
  g_origLoad(model, res);
  Track(model);
}

// Solo usa `this`; rdx y rax se pasan tal cual por si acaso.
using Unload_t = uint64_t (*)(uint8_t* model, void* arg);
Unload_t g_origUnload = nullptr;
uint64_t HookUnload(uint8_t* model, void* arg) {
  Forget(model);
  return g_origUnload(model, arg);
}

// --- 4. setters por índice: (this, bool, int index) ---------------------------
// `this` es el de la interfaz; las cuentas son las de los propios métodos
// (vienen fijas en los patrones): vbtable en this-0x1C8, vector en
// base-0x1A0/-0x198.
uint8_t* BackpackAt(uint8_t* self, int32_t index) {
  if (index < 0) return nullptr;
  __try {
    const uint8_t* vbtable = *reinterpret_cast<uint8_t**>(self - 0x1C8);
    const int32_t off = *reinterpret_cast<const int32_t*>(vbtable + 4);
    uint8_t* begin = *reinterpret_cast<uint8_t**>(self + off - 0x1A0);
    uint8_t* end = *reinterpret_cast<uint8_t**>(self + off - 0x198);
    if (!begin || end <= begin || static_cast<size_t>(index) >= static_cast<size_t>(end - begin) / kPartSize)
      return nullptr;
    uint8_t* part = begin + static_cast<size_t>(index) * kPartSize;
    return IsBackpack(PartName(part)) ? part : nullptr;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return nullptr;
  }
}

using SetPart_t = void (*)(uint8_t* self, uint32_t visible, int32_t index);
SetPart_t g_origSet = nullptr;      // visible = v
SetPart_t g_origSetIf = nullptr;    // si visible != 0: visible = v

void HookSet(uint8_t* self, uint32_t visible, int32_t index) {
  uint8_t* part = BackpackAt(self, index);
  g_origSet(self, visible, index);
  if (part) Sync(part);
}

void HookSetIf(uint8_t* self, uint32_t visible, int32_t index) {
  uint8_t* part = BackpackAt(self, index);
  if (part && g_enabled.load(std::memory_order_relaxed)) {
    // visible está en 0 por nosotros: se hace la cuenta con lo que quiere el juego.
    __try {
      if (part[kPartWanted]) part[kPartWanted] = (visible & 0xFF) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return;
  }
  g_origSetIf(self, visible, index);
  if (part) Sync(part);
}

// --- patrones ----------------------------------------------------------------

// EXModelBase::Load: prólogo y la ruta "ya cargado" ([this+0x270]).
constexpr const char* kLoadPattern =
    "48 89 54 24 10 55 53 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 E8 48 81 EC 18 01 00 00 "
    "48 C7 45 08 FE FF FF FF 48 8B DA 4C 8B E1 8B 51 0C 48 8D 4D 70 E8 ?? ?? ?? ?? 90 "
    "41 80 BC 24 70 02 00 00 00";
// Dentro de Load: la parte nueva con visible = 1 y el push_back al vector
// de +0x28 (confirma que el vector sigue ahí).
constexpr const char* kLoadPushPattern = "C6 45 F0 01";
constexpr const char* kLoadVectorPattern = "49 8D 4C 24 28 E8";

// EXModelBase slot 1 (descarga): libera submodelos y recorre las partes de +0x28.
constexpr const char* kUnloadPattern =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 20 48 8B E9 "
    "48 81 C1 F0 00 00 00 E8 ?? ?? ?? ?? 48 8B CD E8 ?? ?? ?? ?? 48 8D 7D 10 41 BE 03 00 00 00";
constexpr const char* kUnloadPartsPattern = "48 8B 5D 28 48 3B 5D 30";

// Final del bucle `strstr(name, "BACKPACK")` de cada escritor por nombre.
// El lea del string queda 0x0E bytes antes del inicio del patrón. En los dos,
// rbx = la parte y después viene `mov [rbx+10h], al`.
// 2: init de Firis en el campo: visible = (GetEventFlag(7) != 0).
constexpr const char* kFirisPattern =
    "48 83 C3 28 48 3B DF 75 ?? 48 8B 5C 24 30 48 83 C4 20 5F C3 "
    "B9 07 00 00 00 E8 ?? ?? ?? ?? 85 C0 0F 95 C0 88 43 10";
constexpr size_t kFirisPatch = 30;  // "85 C0 0F 95 C0"
// 3: comando de evento: visible = (arg != 0).
constexpr const char* kEventPattern =
    "48 83 C3 28 48 3B DF 75 ?? E9 ?? ?? ?? ?? 85 F6 0F 95 C0 88 43 10";
constexpr size_t kEventPatch = 14;  // "85 F6 0F 95 C0"
constexpr int kStringLea = -0x0E;   // disp32 del lea rdx, "BACKPACK"

constexpr const char* kSetPattern =
    "44 0F B6 D2 4C 8B D9 45 85 C0 78 ?? 48 8B 81 38 FE FF FF 4C 63 48 04 "
    "48 B8 67 66 66 66 66 66 66 66 49 8B 8C 09 68 FE FF FF 4B 2B 8C 19 60 FE FF FF";
constexpr const char* kSetIfPattern =
    "40 53 0F B6 DA 4C 8B D9 45 85 C0 0F 88 ?? ?? ?? ?? 48 8B 81 38 FE FF FF 48 89 7C 24 10 "
    "48 BF 67 66 66 66 66 66 66 66 4C 63 50 04 48 8B C7 4D 8B 8C 0A 68 FE FF FF 4D 2B 8C 0A 60 FE FF FF";

bool StringIsBackpack(const uint8_t* disp) {
  const char* s = reinterpret_cast<const char*>(aob::Rel32(disp));
  __try {
    return strcmp(s, "BACKPACK") == 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

struct Writer {
  const char* what;
  uint8_t* patch;  // nullptr = no encontrado
  uint8_t reg;     // segundo byte del `test r,r`
};

Writer FindWriter(const char* what, const char* pattern, size_t patchAt, uint8_t expectReg) {
  size_t count = 0;
  uint8_t* hit = aob::FindUnique(pattern, &count);
  if (!hit) {
    LOG("NoBackpack: no se encontró %s (%zu coincidencias)", what, count);
    return {what, nullptr, expectReg};
  }
  if (!StringIsBackpack(hit + kStringLea)) {
    LOG("NoBackpack: %s no compara con \"BACKPACK\", no se toca", what);
    return {what, nullptr, expectReg};
  }
  uint8_t* p = hit + patchAt;
  if (p[0] != 0x85 || p[1] != expectReg || p[2] != 0x0F || p[3] != 0x95 || p[4] != 0xC0 || p[5] != 0x88 ||
      p[6] != 0x43 || p[7] != 0x10) {
    LOG("NoBackpack: %s no tiene los bytes esperados, no se toca", what);
    return {what, nullptr, expectReg};
  }
  return {what, p, expectReg};
}

// Memoria ejecutable a menos de 2 GB del exe (para un call rel32).
uint8_t* AllocNear(void* hint, size_t size) {
  SYSTEM_INFO si;
  GetSystemInfo(&si);
  const uintptr_t gran = si.dwAllocationGranularity;
  const uintptr_t at = reinterpret_cast<uintptr_t>(hint);
  for (uintptr_t step = gran; step < 0x70000000; step += gran) {
    for (int dir = -1; dir <= 1; dir += 2) {
      const uintptr_t want = (dir < 0) ? (at > step ? at - step : 0) : at + step;
      if (!want) continue;
      void* p = VirtualAlloc(reinterpret_cast<void*>(want & ~(gran - 1)), size, MEM_RESERVE | MEM_COMMIT,
                             PAGE_EXECUTE_READWRITE);
      if (p) return static_cast<uint8_t*>(p);
    }
  }
  return nullptr;
}

// Stub para un escritor por nombre (rbx = parte):
//   test r,r / setne al / mov [rbx+11h],al / cmp byte [flag],0 / je +2 /
//   xor al,al / ret
void BuildStub(uint8_t* at, uint8_t reg, const volatile uint8_t* flag) {
  const uint8_t code[] = {0x85, reg,  0x0F, 0x95, 0xC0,             // test r,r ; setne al
                          0x88, 0x43, static_cast<uint8_t>(kPartWanted),  // mov [rbx+11h], al
                          0x80, 0x3D, 0,    0,    0,    0,    0x00,  // cmp byte [rip+d], 0
                          0x74, 0x02,                               // je +2
                          0x32, 0xC0,                               // xor al, al
                          0xC3};                                    // ret
  memcpy(at, code, sizeof code);
  const int32_t d = static_cast<int32_t>(const_cast<const uint8_t*>(flag) - (at + 15));
  memcpy(at + 10, &d, 4);
}

bool PatchCall(uint8_t* at, uint8_t* to) {
  uint8_t call[5] = {0xE8};
  const int64_t rel = to - (at + 5);
  if (rel < INT32_MIN || rel > INT32_MAX) return false;
  const int32_t r = static_cast<int32_t>(rel);
  memcpy(call + 1, &r, 4);
  DWORD old = 0;
  if (!VirtualProtect(at, sizeof call, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(at, call, sizeof call);
  VirtualProtect(at, sizeof call, old, &old);
  FlushInstructionCache(GetCurrentProcess(), at, sizeof call);
  return true;
}

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

uint8_t* Find(const char* pattern, const char* what) {
  size_t count = 0;
  uint8_t* hit = aob::FindUnique(pattern, &count);
  if (!hit) LOG("NoBackpack: no se encontró %s (%zu coincidencias), no se hace nada", what, count);
  return hit;
}

bool Install() {
  // Se busca todo antes de tocar nada: o va completo o no va.
  uint8_t* load = Find(kLoadPattern, "el cargador de modelos");
  if (!load) return false;
  if (!aob::FindIn(load, 0x700, kLoadPushPattern) || !aob::FindIn(load, 0x700, kLoadVectorPattern)) {
    LOG("NoBackpack: el cargador de modelos no tiene la forma esperada, no se hace nada");
    return false;
  }
  uint8_t* unload = Find(kUnloadPattern, "la descarga de modelos");
  if (!unload) return false;
  if (!aob::FindIn(unload, 0x100, kUnloadPartsPattern)) {
    LOG("NoBackpack: la descarga de modelos no tiene la forma esperada, no se hace nada");
    return false;
  }
  uint8_t* set = Find(kSetPattern, "el setter de partes");
  uint8_t* setIf = Find(kSetIfPattern, "el setter condicional de partes");
  if (!set || !setIf) return false;
  const Writer writers[] = {
      FindWriter("el init de Firis en el campo", kFirisPattern, kFirisPatch, 0xC0),
      FindWriter("el comando de evento de la mochila", kEventPattern, kEventPatch, 0xF6),
  };
  for (const Writer& w : writers) {
    if (!w.patch) {
      LOG("NoBackpack: falta un escritor de la mochila, no se hace nada");
      return false;
    }
  }
  uint8_t* stubs = AllocNear(load, 0x1000);
  if (!stubs) {
    LOG("NoBackpack: no hay memoria cerca del exe para los stubs, no se hace nada");
    return false;
  }
  g_stubFlag = stubs + 0x80;
  *g_stubFlag = g_enabled.load() ? 1 : 0;
  for (size_t i = 0; i < 2; ++i) BuildStub(stubs + i * 0x20, writers[i].reg, g_stubFlag);
  FlushInstructionCache(GetCurrentProcess(), stubs, 0x100);

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoBackpack: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  struct HookDef {
    void* target;
    void* detour;
    void** orig;
    const char* what;
  } hooks[] = {
      {load, reinterpret_cast<void*>(&HookLoad), reinterpret_cast<void**>(&g_origLoad), "el cargador"},
      {unload, reinterpret_cast<void*>(&HookUnload), reinterpret_cast<void**>(&g_origUnload), "la descarga"},
      {set, reinterpret_cast<void*>(&HookSet), reinterpret_cast<void**>(&g_origSet), "el setter"},
      {setIf, reinterpret_cast<void*>(&HookSetIf), reinterpret_cast<void**>(&g_origSetIf), "el setter condicional"},
  };
  for (const HookDef& h : hooks) {
    const MH_STATUS st = MH_CreateHook(h.target, h.detour, h.orig);
    if (st != MH_OK) {
      LOG("NoBackpack: no se pudo enganchar %s (%s), no se hace nada", h.what, MH_StatusToString(st));
      for (const HookDef& u : hooks) MH_RemoveHook(u.target);
      return false;
    }
  }
  for (const HookDef& h : hooks) MH_EnableHook(h.target);
  for (size_t i = 0; i < 2; ++i) {
    if (!PatchCall(writers[i].patch, stubs + i * 0x20))
      LOG("NoBackpack: no se pudo parchar %s (error %lu)", writers[i].what, GetLastError());
  }
  LOG("NoBackpack: listo, %s (cargador exe+0x%llX, descarga exe+0x%llX, setters exe+0x%llX/0x%llX, "
      "Firis exe+0x%llX, evento exe+0x%llX)",
      g_enabled.load() ? "ON" : "OFF", static_cast<unsigned long long>(Rva(load)),
      static_cast<unsigned long long>(Rva(unload)), static_cast<unsigned long long>(Rva(set)),
      static_cast<unsigned long long>(Rva(setIf)), static_cast<unsigned long long>(Rva(writers[0].patch)),
      static_cast<unsigned long long>(Rva(writers[1].patch)));
  return true;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api))
    api->SetPluginDescription("NoBackpack",
                              "Firis without her giant backpack, like in the prologue. Cosmetic only.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  const bool enabled = GetPrivateProfileIntW(L"NoBackpack", L"Enabled", 1, ini.c_str()) != 0;
  g_enabled.store(enabled);

  // Se engancha aunque esté apagada, para poder prenderla desde el menú.
  if (!Install()) return;

  if (BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = "NoBackpack";
    o.section = L"NoBackpack";
    o.key = L"Enabled";
    o.label = "Hide Firis' backpack";
    o.help = "Firis without her backpack, like in the prologue. Cosmetic only.";
    o.value = enabled;
    o.onChange = &OnChange;
    api->AddOption(&o);
  }
}
