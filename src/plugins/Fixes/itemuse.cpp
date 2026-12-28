// El control vuelve después de usar un objeto en el campo (solo Lydie & Suelle).
//
// Al usar un objeto en algo del campo (una bomba en una roca), el juego arma
// una reacción (FMStateGimmickReactMainStream) con varios pasos, y el
// jugador no se mueve hasta que acaba el último, FMGimmickReactCmpAfterCollect.
// En Firis ese paso termina en el acto cuando la acción del jugador fue usar
// un objeto. En Lydie esa revisión no está: espera a que termine la animación
// del jugador (unos 2.6 s), mientras los enemigos siguen moviéndose y te
// alcanzan en cuanto vuelve el control.
//
// El propio paso de Lydie ya tiene una salida temprana: si la bandera +0xA5
// de la reacción vale 1, hace lo mismo que al terminar normal y termina. Se
// prende solo mientras corre ese paso y solo en reacciones que incluyen
// FMGimmickReactCmpGimmickItemUse (usar un objeto); luego se deja como
// estaba. Recolectar, cofres y lo demás no cambian.
//
// Todo se encuentra por RTTI (vtables) y se valida con un patrón de bytes.
#include "itemuse.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>

#include "aob.h"

namespace {

using Log_t = void (*)(const char*, ...);
Log_t g_log = nullptr;
#define LOG(...) g_log(__VA_ARGS__)

std::atomic<bool> g_enabled{true};

using Start_t = void (*)(void*);
using Update_t = bool (*)(void*);

Start_t g_origItemUseStart = nullptr;
Start_t g_origAfterStart = nullptr;
Update_t g_origAfterUpdate = nullptr;

constexpr size_t kEarlyFlag = 0xA5;  // byte de la reacción: terminar ya

// Todo corre en el hilo del juego.
void* g_itemUseStream = nullptr;  // reacción que usó un objeto
void* g_activeStream = nullptr;   // reacción cuyo AfterCollect se adelanta

void* Stream(void* component) { return *reinterpret_cast<void**>(static_cast<uint8_t*>(component) + 8); }

void HkItemUseStart(void* self) {
  g_itemUseStream = Stream(self);
  g_origItemUseStart(self);
}

void HkAfterStart(void* self) {
  void* s = Stream(self);
  g_activeStream = (s && s == g_itemUseStream) ? s : nullptr;
  g_itemUseStream = nullptr;
  g_origAfterStart(self);
}

bool HkAfterUpdate(void* self) {
  void* s = Stream(self);
  if (!s || s != g_activeStream || !g_enabled.load(std::memory_order_relaxed)) return g_origAfterUpdate(self);
  uint8_t& flag = *(static_cast<uint8_t*>(s) + kEarlyFlag);
  const uint8_t old = flag;
  flag = 1;
  const bool done = g_origAfterUpdate(self);
  flag = old;
  if (done) g_activeStream = nullptr;
  return done;
}

// --- RTTI -----------------------------------------------------------------------
template <typename T>
T Rd(const void* p, size_t off) {
  T v;
  std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v);
  return v;
}

void** FindVTable(const char* name) {
  auto base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  auto sec = IMAGE_FIRST_SECTION(nt);
  uint8_t *rd = nullptr, *dt = nullptr;
  size_t rdLen = 0, dtLen = 0;
  for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
    if (!std::memcmp(sec[i].Name, ".rdata", 7)) {
      rd = base + sec[i].VirtualAddress;
      rdLen = sec[i].Misc.VirtualSize;
    } else if (!std::memcmp(sec[i].Name, ".data", 6)) {
      dt = base + sec[i].VirtualAddress;
      dtLen = sec[i].Misc.VirtualSize;
    }
  }
  if (!rd || !dt) return nullptr;
  const size_t nlen = std::strlen(name) + 1;
  uint8_t* str = nullptr;
  for (uint8_t* p = dt; p + nlen <= dt + dtLen; ++p)
    if (*p == '.' && !std::memcmp(p, name, nlen)) {
      str = p;
      break;
    }
  if (!str) return nullptr;
  const uint32_t td = static_cast<uint32_t>(str - 16 - base);
  void** found = nullptr;
  int count = 0;
  for (uint8_t* p = rd; p + 24 <= rd + rdLen; p += 4) {
    if (Rd<uint32_t>(p, 0) != 1 || Rd<uint32_t>(p, 4) != 0 || Rd<uint32_t>(p, 12) != td) continue;
    const uint64_t colVa = reinterpret_cast<uint64_t>(p);
    for (uint8_t* q = rd; q + 8 <= rd + rdLen; q += 8)
      if (Rd<uint64_t>(q, 0) == colVa) {
        found = reinterpret_cast<void**>(q + 8);
        ++count;
      }
  }
  return count == 1 ? found : nullptr;
}

// El update de AfterCollect de Lydie: llama a su vfunc +0x140, y si no es 1
// revisa la bandera de terminar ya:
//   mov rax,[rdi+8] ; cmp byte ptr [rax+0A5h],1 ; je
const char kAfterUpdateCheck[] = "FF 92 40 01 00 00 83 F8 01 74 ?? 48 8B 47 08 80 B8 A5 00 00 00 01 74";

void** g_itemUse = nullptr;
void** g_after = nullptr;

bool Hook() {
  void** itemUse = g_itemUse;
  void** after = g_after;
  void* targets[] = {itemUse[5], after[5], after[6]};
  void* detours[] = {reinterpret_cast<void*>(&HkItemUseStart), reinterpret_cast<void*>(&HkAfterStart),
                     reinterpret_cast<void*>(&HkAfterUpdate)};
  void** origs[] = {reinterpret_cast<void**>(&g_origItemUseStart), reinterpret_cast<void**>(&g_origAfterStart),
                    reinterpret_cast<void**>(&g_origAfterUpdate)};
  for (int i = 0; i < 3; ++i)
    if (MH_CreateHook(targets[i], detours[i], origs[i]) != MH_OK) {
      LOG("Fixes: no se pudo enganchar, no se hace nada");
      for (int j = 0; j < i; ++j) MH_RemoveHook(targets[j]);
      return false;
    }
  for (void* t : targets) MH_EnableHook(t);
  auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  LOG("Fixes: control tras usar objetos (ItemUse +%llX, AfterCollect +%llX/+%llX)",
      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(itemUse[5]) - base),
      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(after[5]) - base),
      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(after[6]) - base));
  return true;
}

}  // namespace

namespace itemuse {

bool Find() {
  g_itemUse = FindVTable(".?AVFMGimmickReactCmpGimmickItemUse@@");
  g_after = FindVTable(".?AVFMGimmickReactCmpAfterCollect@@");
  return g_itemUse && g_after && aob::FindIn(static_cast<uint8_t*>(g_after[6]), 0x60, kAfterUpdateCheck);
}

bool Install(bool on, void (*log)(const char*, ...)) {
  g_log = log;
  g_enabled.store(on);
  return Hook();
}

void Enable(bool on) { g_enabled.store(on, std::memory_order_relaxed); }

}  // namespace itemuse
