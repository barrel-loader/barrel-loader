// Sophie: el cursor del juego ya no sale al recoger algo.
//
// El cursor (UIMouseCursor) tiene dos modos (exe+0x1473A0 y exe+0x147C00):
//   +0x6B8  0 = automático, 1 = suelto, 2 = quieto
//   +0x6BC  0 = automático, 1 = escondido, 2 = a la vista
// En el campo los dos van en automático. La lista de objetos (ItemSelect,
// exe+0x291670) los cambia a "suelto y a la vista" en cuanto se crea.
//
// Cada vez que se recoge algo entra FMStateGetItem (exe+0x90530), y ese crea de
// una vez la lista de "la bolsa está llena", aunque casi nunca la enseñe. El
// cursor se quedaba a la vista hasta que Sophie se volvía a mover.
//
// Aquí: al crearse el estado se dejan los modos como estaban, y solo se cambian
// mientras de verdad se ve la lista (paso 2 del estado, exe+0x914D0).
//
// Firis y Lydie & Suelle crean esa lista hasta que hace falta: no les pasa.
#include "gathercursor.h"

#include <windows.h>

#include <MinHook.h>

#include <cstdint>

#include "aob.h"

namespace gathercursor {
namespace {

constexpr size_t kMove = 0x6B8, kShow = 0x6BC;     // UIMouseCursor
constexpr size_t kSteps = 0x18, kStep = 0x88;      // FMStateGetItem -> pasos -> paso actual
constexpr int kListStep = 2;

using Create_t = void* (*)(void* self);
using List_t = int (*)(void* self, float dt);

uint8_t* g_create = nullptr;
uint8_t* g_list = nullptr;
uint8_t** g_cursor = nullptr;  // el singleton
Create_t oCreate = nullptr;
List_t oList = nullptr;

int32_t& Field(uint8_t* p, size_t at) { return *reinterpret_cast<int32_t*>(p + at); }

void* HkCreate(void* self) {
  uint8_t* c = *g_cursor;
  const int32_t move = c ? Field(c, kMove) : 0, show = c ? Field(c, kShow) : 0;
  void* made = oCreate(self);
  if (c && c == *g_cursor) Field(c, kMove) = move, Field(c, kShow) = show;
  return made;
}

int HkList(void* self, float dt) {
  const int r = oList(self, dt);
  uint8_t* c = *g_cursor;
  uint8_t* steps = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(self) + kSteps);
  if (c && steps) {
    const bool open = Field(steps, kStep) == kListStep;
    Field(c, kMove) = open ? 1 : 0;
    Field(c, kShow) = open ? 2 : 0;
  }
  return r;
}

}  // namespace

bool Find() {
  g_create = aob::FindUnique(
      "48 89 5C 24 18 48 89 7C 24 20 55 48 8B EC 48 83 EC 50 4C 89 74 24 68 48 8B F9 E8 ?? ?? ?? ?? 45 33 F6 "
      "C7 45 E0 31 00 00 00 4C 89 77 18");
  g_list = aob::FindUnique(
      "40 53 48 83 EC 50 48 8B D9 0F 29 74 24 40 48 8B 49 40 0F 28 F1 E8 ?? ?? ?? ?? 48 8B 4B 40 0F 28 CE E8 "
      "?? ?? ?? ?? 48 8B 4B 40 E8 ?? ?? ?? ?? 0F 28 74 24 40 85 C0 74 1D 83 F8 01 0F 85 ?? ?? ?? ?? 48 8B 4B 18 "
      "8D 50 03");
  if (!g_create || !g_list) return false;
  g_cursor = nullptr;
  for (uint8_t* p : aob::FindAll("C7 80 BC 06 00 00 02 00 00 00 48 8B 05 ?? ?? ?? ?? C7 80 B8 06 00 00 01 00 00 00")) {
    auto** at = reinterpret_cast<uint8_t**>(aob::Rel32(p + 13));
    if (g_cursor && g_cursor != at) return false;
    g_cursor = at;
  }
  return g_cursor != nullptr;
}

bool Install(void (*log)(const char*, ...)) {
  if (MH_CreateHook(g_create, reinterpret_cast<void*>(&HkCreate), reinterpret_cast<void**>(&oCreate)) != MH_OK)
    return false;
  if (MH_CreateHook(g_list, reinterpret_cast<void*>(&HkList), reinterpret_cast<void**>(&oList)) != MH_OK) {
    MH_RemoveHook(g_create);
    return false;
  }
  for (void* t : {g_list, g_create}) {
    if (MH_EnableHook(t) == MH_OK) continue;
    for (void* u : {g_list, g_create}) MH_DisableHook(u), MH_RemoveHook(u);
    return false;
  }
  if (log) {
    auto rva = [](const void* p) {
      return static_cast<unsigned long long>(static_cast<const uint8_t*>(p) -
                                             reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)));
    };
    log("Fixes: cursor al recoger (estado exe+0x%llX, lista exe+0x%llX, cursor exe+0x%llX)", rva(g_create),
        rva(g_list), rva(g_cursor));
  }
  return true;
}

}  // namespace gathercursor
