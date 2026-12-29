// NoLP — apaga el sistema de LP (la energía que gasta Firis en el campo).
//
// Cómo funciona LP en el juego:
//   LP es un solo entero global (el que la partida guarda como m_nLifePoint).
//   Máximo = base global + 100. Todo lo que lo cambia pasa por AddLP(delta):
//   caminar por el campo (-1 cada tanto), recolectar, pelear, ítems y
//   recetas que lo recuperan (delta > 0). AddLP ya trae un camino del propio
//   juego que ignora los cobros (delta < 0) y regresa sin tocar nada. Si LP
//   llega a 0, AddLP dispara el "LP agotado" (descanso forzado o regreso al
//   taller). Dormir usa SetLP(máximo).
//
//   Todo lo que lee LP usa GetLP(): el HUD, el aviso de cansancio (que va con
//   GetLP / máximo), las condiciones de evento LIFE_POINT_* y el resto.
//
//   El HUD de LP del campo es la clase FMLPStatus. Su SetVisible hace
//   visible = pedido && evento_visto(EVENT_MM02_280), el evento de la primera
//   salida de Ertona. Por eso en el prólogo no sale. Ese mismo "evento visto"
//   lo consulta el juego en otros 10 lugares que no tienen que ver con LP, y
//   AddLP no lo consulta, así que fingir que no se ha visto no apaga el
//   cobro (por eso el aviso de cansancio salía aunque el HUD no estuviera).
//
// Qué hace el plugin (nunca escribe LP ni nada de la partida):
//   - AddLP: con la opción prendida, los cobros (delta < 0) se ignoran, igual
//     que en el camino del juego que ya lo hace. Las recuperaciones pasan.
//   - GetLP: con la opción prendida devuelve el máximo. Así nada ve LP bajo:
//     ni avisos de cansancio ni condiciones de "poco LP". El valor real se
//     queda como esté y es el que se guarda.
//   - FMLPStatus: SetVisible y su update por frame esconden el HUD mientras
//     la opción está prendida. Lo que pidió el juego sigue en su byte +8, así
//     que al apagar la opción se vuelve a llamar SetVisible con eso. Una
//     marca en un byte de relleno (+9) dice qué HUD escondimos.
//
// Todo se busca con patrones AOB y se valida; si algo no cuadra, no se
// aplica nada y el juego queda como siempre.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

#include "aob.h"
#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

std::atomic<bool> g_enabled{true};

const volatile int32_t* g_lp = nullptr;  // LP actual (global del juego)
using GetMaxLP_t = int32_t (*)();
GetMaxLP_t g_getMaxLP = nullptr;

// --- AddLP(delta, ?) ---------------------------------------------------------
using AddLP_t = void (*)(int32_t delta, int32_t arg);
AddLP_t g_origAddLP = nullptr;
std::atomic<int> g_blocked{0};

void HookAddLP(int32_t delta, int32_t arg) {
  if (delta < 0 && g_enabled.load(std::memory_order_relaxed)) {
    const int n = g_blocked.fetch_add(1, std::memory_order_relaxed) + 1;
    if (n <= 5 || n % 200 == 0) LOG("NoLP: cobro de %d LP ignorado (van %d)", -delta, n);
    return;
  }
  g_origAddLP(delta, arg);
}

// --- GetLP() -----------------------------------------------------------------
// No se llama al original: es `mov eax, [LP]; ret`.
int32_t HookGetLP() {
  if (g_enabled.load(std::memory_order_relaxed)) return g_getMaxLP();
  return *g_lp;
}

// --- FMLPStatus (HUD de LP) --------------------------------------------------
// +0x08 visible pedido (byte), +0x09 relleno (marca nuestra), +0x20 interior
// cuyo primer campo es el nodo de UI.
constexpr size_t kWanted = 0x08;
constexpr size_t kMark = 0x09;
constexpr size_t kInner = 0x20;
constexpr uint8_t kMagic = 0x4C;  // 'L'

using SetVisible_t = void (*)(uint8_t* self, uint32_t visible);
using Update_t = void (*)(uint8_t* self);
using NodeVisible_t = void (*)(void* node, uint32_t visible);
SetVisible_t g_origSetVisible = nullptr;
Update_t g_origUpdate = nullptr;
NodeVisible_t g_nodeVisible = nullptr;
std::atomic<int> g_hidden{0};

void Hide(uint8_t* self) {
  void* node = nullptr;
  __try {
    const uint8_t* inner = *reinterpret_cast<uint8_t* const*>(self + kInner);
    if (!inner) return;
    node = *reinterpret_cast<void* const*>(inner);
    if (!node) return;
    self[kMark] = kMagic;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return;
  }
  g_nodeVisible(node, 0);
  if (g_hidden.exchange(1, std::memory_order_relaxed) == 0) LOG("NoLP: HUD de LP escondido");
}

void HookSetVisible(uint8_t* self, uint32_t visible) {
  g_origSetVisible(self, visible);
  if (g_enabled.load(std::memory_order_relaxed)) Hide(self);
}

void HookUpdate(uint8_t* self) {
  g_origUpdate(self);
  if (g_enabled.load(std::memory_order_relaxed)) {
    Hide(self);
  } else if (self[kMark] == kMagic) {
    // Se apagó la opción: que el juego decida otra vez con lo que pidió.
    self[kMark] = 0;
    g_origSetVisible(self, self[kWanted]);
    g_hidden.store(0, std::memory_order_relaxed);
    LOG("NoLP: HUD de LP de vuelta como lo quiere el juego");
  }
}

void OnChange(int32_t value, void*) {
  g_enabled.store(value != 0, std::memory_order_relaxed);
  LOG("NoLP: %s (LP real %d de %d)", value ? "ON" : "OFF", g_lp ? *g_lp : -1, g_getMaxLP ? g_getMaxLP() : -1);
}

// --- patrones ----------------------------------------------------------------

// AddLP: si delta < 0 pregunta si se cobra (call + dos "eventos vistos"),
// escala por un multiplicador y suma con tope en base + 100.
constexpr const char* kAddLPPattern =
    "40 53 48 83 EC 40 8B D9 85 C9 79 ?? E8 ?? ?? ?? ?? 84 C0 0F 85 ?? ?? ?? ?? "
    "38 05 ?? ?? ?? ?? 74 ?? 38 05 ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? "
    "66 0F 6E C3 0F 5B C0 F3 0F 59 05 ?? ?? ?? ?? F3 0F 2C D8 "
    "8B 0D ?? ?? ?? ?? 8B 05 ?? ?? ?? ?? 48 89 7C 24 50 83 C0 64";
constexpr size_t kAddLPCur = 0x42;   // disp32 de `mov ecx, [LP]`
constexpr size_t kAddLPBase = 0x48;  // disp32 de `mov eax, [base del máximo]`

constexpr const char* kGetterPattern = "8B 05 ?? ?? ?? ?? C3";              // mov eax,[x]; ret
constexpr const char* kMaxPattern = "8B 05 ?? ?? ?? ?? 83 C0 64 C3";        // mov eax,[x]; add eax,100; ret

// FMLPStatus::SetVisible y, pegado, el thunk de su update:
//   [this+8] = v; al = evento_visto(0x3B) & v; jmp NodeVisible(**[this+20h], al)
//   mov rcx, [rcx+20h]; jmp Update
constexpr const char* kSetVisiblePattern =
    "40 53 48 83 EC 20 48 8B D9 88 51 08 B9 3B 00 00 00 E8 ?? ?? ?? ?? "
    "48 8B 4B 20 22 43 08 0F B6 D0 48 8B 09 48 83 C4 20 5B E9 ?? ?? ?? ?? "
    "CC CC CC 48 8B 49 20 E9";
constexpr size_t kSetVisibleNode = 0x29;  // disp32 del jmp a NodeVisible
constexpr size_t kUpdateThunk = 0x30;
// NodeVisible: v ? [n+0CCh] |= 1 : [n+0CCh] &= ~1
constexpr const char* kNodeVisiblePattern = "84 D2 74 08 83 89 CC 00 00 00 01 C3 83 A1 CC 00 00 00 FE C3";

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

// La única función `pattern` cuyo disp32 (en +2) apunta a `target`.
uint8_t* FindReader(const char* pattern, const uint8_t* target, const char* what) {
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(GetModuleHandleW(nullptr));
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(reinterpret_cast<const uint8_t*>(dos) + dos->e_lfanew);
  const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  uint8_t* found = nullptr;
  int count = 0;
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
    if (memcmp(sec->Name, ".text", 6) != 0) continue;
    uint8_t* p = const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(dos)) + sec->VirtualAddress;
    size_t left = sec->Misc.VirtualSize;
    while (uint8_t* hit = aob::FindIn(p, left, pattern)) {
      if (aob::Rel32(hit + 2) == target) {  // mov eax, [rip+disp32]: 6 bytes
        found = hit;
        ++count;
      }
      left -= static_cast<size_t>(hit + 1 - p);
      p = hit + 1;
    }
  }
  if (count != 1) {
    LOG("NoLP: no se encontró %s (%d coincidencias), no se hace nada", what, count);
    return nullptr;
  }
  return found;
}

uint8_t* Find(const char* pattern, const char* what) {
  size_t count = 0;
  uint8_t* hit = aob::FindUnique(pattern, &count);
  if (!hit) LOG("NoLP: no se encontró %s (%zu coincidencias), no se hace nada", what, count);
  return hit;
}

bool Install() {
  // Se busca todo antes de tocar nada: o va completo o no va.
  uint8_t* addLP = Find(kAddLPPattern, "AddLP");
  if (!addLP) return false;
  const uint8_t* lp = aob::Rel32(addLP + kAddLPCur);
  const uint8_t* maxBase = aob::Rel32(addLP + kAddLPBase);

  uint8_t* getLP = FindReader(kGetterPattern, lp, "GetLP");
  uint8_t* getMax = FindReader(kMaxPattern, maxBase, "GetMaxLP");
  if (!getLP || !getMax) return false;

  uint8_t* setVisible = Find(kSetVisiblePattern, "el HUD de LP (FMLPStatus::SetVisible)");
  if (!setVisible) return false;
  uint8_t* node = aob::Rel32(setVisible + kSetVisibleNode);
  if (aob::FindIn(node, 20, kNodeVisiblePattern) != node) {
    LOG("NoLP: el setter de visibilidad del HUD no tiene la forma esperada, no se hace nada");
    return false;
  }
  uint8_t* update = setVisible + kUpdateThunk;
  // El update de verdad (a donde salta el thunk) lee LP con GetLP.
  uint8_t* updateBody = aob::Rel32(update + 5);
  bool readsLP = false;
  for (uint8_t* p = updateBody; p < updateBody + 0x40; ++p)
    if (*p == 0xE8 && aob::Rel32(p + 1) == getLP) readsLP = true;
  if (!readsLP) {
    LOG("NoLP: el update del HUD de LP no tiene la forma esperada, no se hace nada");
    return false;
  }

  g_lp = reinterpret_cast<const volatile int32_t*>(lp);
  g_getMaxLP = reinterpret_cast<GetMaxLP_t>(getMax);
  g_nodeVisible = reinterpret_cast<NodeVisible_t>(node);

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoLP: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return false;
  }
  struct HookDef {
    void* target;
    void* detour;
    void** orig;
    const char* what;
  } hooks[] = {
      {addLP, reinterpret_cast<void*>(&HookAddLP), reinterpret_cast<void**>(&g_origAddLP), "AddLP"},
      {getLP, reinterpret_cast<void*>(&HookGetLP), nullptr, "GetLP"},
      {setVisible, reinterpret_cast<void*>(&HookSetVisible), reinterpret_cast<void**>(&g_origSetVisible),
       "FMLPStatus::SetVisible"},
      {update, reinterpret_cast<void*>(&HookUpdate), reinterpret_cast<void**>(&g_origUpdate), "FMLPStatus::Update"},
  };
  for (const HookDef& h : hooks) {
    const MH_STATUS st = MH_CreateHook(h.target, h.detour, h.orig);
    if (st != MH_OK) {
      LOG("NoLP: no se pudo enganchar %s (%s), no se hace nada", h.what, MH_StatusToString(st));
      for (const HookDef& u : hooks) MH_RemoveHook(u.target);
      return false;
    }
  }
  for (const HookDef& h : hooks) MH_EnableHook(h.target);
  LOG("NoLP: listo, %s (AddLP exe+0x%llX, GetLP exe+0x%llX, GetMaxLP exe+0x%llX, HUD exe+0x%llX, LP en exe+0x%llX)",
      g_enabled.load() ? "ON" : "OFF", static_cast<unsigned long long>(Rva(addLP)),
      static_cast<unsigned long long>(Rva(getLP)), static_cast<unsigned long long>(Rva(getMax)),
      static_cast<unsigned long long>(Rva(setVisible)), static_cast<unsigned long long>(Rva(lp)));
  return true;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api))
    api->SetPluginDescription("NoLP",
                              "Turns off LP, the energy Firis spends walking, gathering and fighting in the field.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  const bool enabled = GetPrivateProfileIntW(L"NoLP", L"Enabled", 1, ini.c_str()) != 0;
  g_enabled.store(enabled);

  // Se engancha aunque esté apagado, para poder prenderlo desde el menú.
  if (!Install()) return;

  if (BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = "NoLP";
    o.section = L"NoLP";
    o.key = L"Enabled";
    o.label = "No LP";
    o.help = "LP never goes down: no LP gauge, no tired warnings. Saves are not changed.";
    o.value = enabled;
    o.onChange = &OnChange;
    api->AddOption(&o);
  }
}
