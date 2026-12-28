// El puntero quieto ya no jala la selección de los menús (los tres juegos).
//
// El manejador del puntero del juego (Firis exe+0x1BC290, Lydie exe+0x2404D0,
// Sophie exe+0x148210) mira cada cuadro qué hay debajo y, si cambió, selecciona
// eso. Cuando la lista se recorre con las flechas, debajo del puntero queda
// otro renglón y el juego lo toma como si se hubiera movido el ratón: la
// selección brinca allá.
//
// El juego ya trae un seguro: una bandera que deja de contar el puntero
// hasta que el ratón se mueva. Le faltan dos cosas:
//   - Solo la prende la rueda; las flechas y el control nunca.
//   - Se quita con un movimiento de más de 200 pixeles por segundo en un solo
//     cuadro (200 * dt): a 60 FPS son 4 pixeles, pero a 240 basta uno.
// Aquí:
//   - La función de las listas que pregunta por las direcciones (Firis
//     exe+0x5D02B0) también prende la bandera cuando contesta que sí.
//   - Para quitarla hay que mover el ratón kMove pixeles, igual a cualquier
//     FPS. Si se queda quieto, la cuenta empieza otra vez.
//   - Con la rueda es un poco más estricto, porque al girarla rápido la mano
//     arrastra el ratón: mientras gira y kWheelMs después no cuenta ningún
//     movimiento, y luego hay que moverlo kMoveWheel pixeles. Con más (500 ms
//     y 40 pixeles) se sentía atorado al retomar el ratón. El juego escribe un 1 en la
//     bandera con cada paso de la rueda; aquí se deja en 2 (el juego solo mira
//     si es cero), así que un 1 es un paso nuevo.
//   - Al quitarse se olvida lo último que hubo debajo, para que el puntero
//     seleccione de una vez el renglón donde está.
// Un clic mientras el puntero no cuenta confirma lo que está resaltado, como ya
// hacía el juego después de la rueda.
#include "menumouse.h"

#include <windows.h>

#include <intrin.h>

#include <MinHook.h>

#include <atomic>
#include <cmath>

#include "aob.h"

namespace menumouse {
namespace {

constexpr float kMove = 8.0f;        // después de teclas o control
constexpr float kMoveWheel = 12.0f;  // después de la rueda
constexpr ULONGLONG kWheelMs = 150;
constexpr uint8_t kSeen = 2;
constexpr ULONGLONG kIdleMs = 300;

using Moved_t = void (*)(uint8_t* self, int* dx, int* dy, float dt);
using ListKey_t = uint8_t (*)(void* list, int action, uint8_t trigger);

struct Found {
  uint8_t* moved = nullptr;    // ¿se movió el ratón lo suficiente?
  uint8_t* ret = nullptr;      // a dónde regresa cuando la llama el manejador
  uint8_t* listKey = nullptr;  // ¿está apretada esta acción de lista?
  uint8_t* flag = nullptr;     // puntero apagado hasta que se mueva el ratón
  uint32_t last = 0;           // lo último que hubo debajo del puntero
} g;

std::atomic<bool> g_on{true};
Moved_t oMoved = nullptr;
ListKey_t oListKey = nullptr;

float g_x = 0, g_y = 0;  // lo que se ha movido desde que se apagó
float g_need = kMove;
ULONGLONG g_movedAt = 0, g_calledAt = 0, g_quietUntil = 0;
ULONGLONG (*g_clock)() = &GetTickCount64;

void HkMoved(uint8_t* self, int* dx, int* dy, float dt) {
  // En Sophie también la usa el mapa del mundo: ahí se queda como es.
  if (!g_on.load(std::memory_order_relaxed) || _ReturnAddress() != g.ret) return oMoved(self, dx, dy, dt);
  oMoved(self, dx, dy, 0.0f);  // sin umbral: lo que se movió en este cuadro
  const ULONGLONG now = g_clock();
  if (now - g_calledAt > kIdleMs) g_x = g_y = 0;  // apenas se apagó
  g_calledAt = now;
  if (*g.flag == 1) {  // un paso de la rueda
    *g.flag = kSeen;
    g_need = kMoveWheel;
    g_quietUntil = now + kWheelMs;
  }
  if (now < g_quietUntil) {
    g_x = g_y = 0;
    *dx = *dy = 0;
    return;
  }
  if (*dx || *dy) {
    g_movedAt = now;
    g_x += static_cast<float>(*dx);
    g_y += static_cast<float>(*dy);
  } else if (now - g_movedAt > kIdleMs) {
    g_x = g_y = 0;
  }
  if (g_x * g_x + g_y * g_y < g_need * g_need) {
    *dx = *dy = 0;
    return;
  }
  g_x = g_y = 0;
  *dx = 1;  // distinto de cero: el juego quita la bandera y sigue con el puntero
  if (g.last) *reinterpret_cast<void**>(self + g.last) = nullptr;  // solo se compara, nunca se usa
}

uint8_t HkListKey(void* list, int action, uint8_t trigger) {
  const uint8_t r = oListKey(list, action, trigger);
  // 0-3 direcciones, 6 y 7 páginas. 4 y 5 son confirmar y cancelar, que
  // también salen del ratón; 8 es una tecla que se combina.
  if (r && g_on.load(std::memory_order_relaxed) && ((action >= 0 && action <= 3) || action == 6 || action == 7)) {
    g_x = g_y = 0;
    g_need = kMove;
    g_quietUntil = 0;
    g_movedAt = g_calledAt = g_clock();
    *g.flag = kSeen;
  }
  return r;
}

bool InText(const uint8_t* p) {
  MEMORY_BASIC_INFORMATION m;
  return p && VirtualQuery(p, &m, sizeof m) && m.State == MEM_COMMIT &&
         (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

}  // namespace

bool Find() {
  g = {};
  // En el manejador: cmp byte [bandera],sil / je / movaps xmm3,xmm8 (dt) /
  // mov [rbp+70],esi / lea r8,[rbp+80] / mov [rbp+80],esi / lea rdx,[rbp+70] /
  // mov rcx,rdi / call moved / cmp [rbp+70],esi / jne / cmp [rbp+80],esi / je /
  // mov byte [bandera],sil
  uint8_t* at = aob::FindUnique(
      "40 38 35 ?? ?? ?? ?? 74 ?? 41 0F 28 D8 89 75 70 4C 8D 85 80 00 00 00 89 B5 80 00 00 00 48 8D 55 70 48 8B CF "
      "E8 ?? ?? ?? ?? 39 75 70 75 ?? 39 B5 80 00 00 00 0F 84 ?? ?? ?? ?? 40 88 35");
  if (!at) return false;
  g.flag = aob::Rel32(at + 3);
  if (aob::Rel32(at + 61) != g.flag) return false;
  g.moved = aob::Rel32(at + 37);
  g.ret = at + 41;
  // cmp [rdi+último],rdx / je
  if (uint8_t* p = aob::FindIn(at, 0x180, "48 39 97 ?? ?? 00 00 74")) g.last = *reinterpret_cast<uint32_t*>(p + 3);

  // xor r8d,r8d / xor edx,edx / mov rcx,lista / call: "¿arriba?" en las dos
  // clases de lista, justo después de que la rueda prende la bandera.
  int sites = 0;
  for (uint8_t* p : aob::FindAll("45 33 C0 33 D2 48 8B ?? E8")) {
    bool near_ = false;
    for (uint8_t* q = p - 0x60; q < p && !near_; ++q)
      near_ = (q[0] == 0x40 || q[0] == 0x44) && q[1] == 0x88 && (q[2] & 0xC7) == 0x05 && aob::Rel32(q + 3) == g.flag;
    if (!near_) continue;
    uint8_t* fn = aob::Rel32(p + 9);
    if (g.listKey && g.listKey != fn) return false;
    g.listKey = fn;
    ++sites;
  }
  return sites == 2 && InText(g.moved) && InText(g.listKey);
}

bool Install(bool on, void (*log)(const char*, ...)) {
  g_on = on;
  void* targets[] = {g.moved, g.listKey};
  if (MH_CreateHook(targets[0], reinterpret_cast<void*>(&HkMoved), reinterpret_cast<void**>(&oMoved)) != MH_OK)
    return false;
  if (MH_CreateHook(targets[1], reinterpret_cast<void*>(&HkListKey), reinterpret_cast<void**>(&oListKey)) != MH_OK) {
    MH_RemoveHook(targets[0]);
    return false;
  }
  for (void* t : targets) {
    if (MH_EnableHook(t) == MH_OK) continue;
    for (void* u : targets) MH_DisableHook(u), MH_RemoveHook(u);
    return false;
  }
  if (log) {
    auto rva = [](const uint8_t* p) {
      return static_cast<unsigned long long>(p - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)));
    };
    log("Fixes: puntero de los menús (movimiento exe+0x%llX, teclas exe+0x%llX, bandera exe+0x%llX, último +0x%X)",
        rva(g.moved), rva(g.listKey), rva(g.flag), g.last);
  }
  return true;
}

void Enable(bool on) { g_on = on; }

}  // namespace menumouse
