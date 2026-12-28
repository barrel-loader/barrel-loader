// Los botones de los remates en cadena (solo Firis).
//
// En un remate en cadena salen hasta cuatro personajes, cada uno con su botón.
// Con mando, el icono del primero y del cuarto está volteado: dice el botón de
// la derecha (B / ○) y se escoge con el de abajo (A / ×), o al revés. Pasa con
// las dos posiciones de la opción del launcher de qué botón confirma, porque
// el icono y el botón cambian juntos.
//
// Leído del código (igual con o sin el plugin):
//   - Al apretar, el juego pregunta por "cancelar" para el primero, □ para el
//     segundo, △ para el tercero y "confirmar" para el cuarto. "Confirmar" y
//     "cancelar" siguen la opción del launcher (IS_CIRCLE_DECIDE), como en los
//     menús.
//   - Con teclado, el texto de cada uno sale de ese mismo botón: está bien.
//   - Con mando, el icono sale de una lista (Y, B, A, X: arriba, derecha,
//     abajo, izquierda). Para el primero toma B si confirma ○ y A si no; para
//     el cuarto, al revés. Es lo contrario de lo que se lee.
//
// El arreglo cambia solo el dibujo: el primero enseña el botón de cancelar y
// el cuarto el de confirmar. Qué botón escoge a quién no cambia, y sigue la
// opción del launcher. Son dos instrucciones dentro de la función que arma
// cada personaje en pantalla, 3 bytes en total:
//   cuarto:  setne bl            -> sete bl      (9 + b    -> 10 - b)
//   primero: neg al; sbb ebx,ebx -> cmp al,1; sbb ebx,ebx  (10 - b -> 9 + b)
// con b = 1 si confirma ○. ButtonIcons cambia el dibujo de esa lista, no cuál
// se escoge, así que funciona igual con sus iconos.
#include "chainbuttons.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>

#include "aob.h"

namespace chainbuttons {
namespace {

// En la función que arma cada personaje del remate (clone_chara_%d), qué
// imagen de la lista lleva su botón; edi = el personaje (0 a 3):
//   +0x16  cmp byte [opción], r12b    +0x1D  setne bl   (cuarto)
//   +0x33  movzx eax, byte [opción]   +0x3A  neg al     (primero)
constexpr const char* kIcon =
    "85 FF 74 ?? 83 E9 01 74 ?? 83 E9 01 74 ?? ?? 8B ?? 83 F9 01 75 ?? ?? 38 ?? ?? ?? ?? ?? 0F 95 C3 83 C3 09 EB ?? "
    "BB 08 00 00 00 EB ?? BB 0B 00 00 00 EB ?? 0F B6 05 ?? ?? ?? ?? F6 D8 1B DB 83 C3 0A";
// La que lee IS_CIRCLE_DECIDE de Setting.ini (la misma que usan KeyMap y
// ModernFeatures): para comprobar que las dos leen esa opción.
constexpr const char* kDecide =
    "48 83 EC 28 48 8B 0D ?? ?? ?? ?? 4C 8D 05 ?? ?? ?? ?? 48 81 C1 ?? 00 00 00 C6 05 ?? ?? ?? ?? 01 "
    "45 33 C9 48 8D 15 ?? ?? ?? ?? 48 8B 01 FF 50 20 83 F8 01 0F 94 05";

constexpr size_t kFourth = 0x1D, kFirst = 0x3A;
constexpr uint8_t kFourthGame[] = {0x0F, 0x95, 0xC3}, kFourthFixed[] = {0x0F, 0x94, 0xC3};
constexpr uint8_t kFirstGame[] = {0xF6, 0xD8}, kFirstFixed[] = {0x3C, 0x01};

uint8_t* g_code = nullptr;
LogFn g_log = nullptr;
std::atomic<bool> g_on{false};
SRWLOCK g_lock = SRWLOCK_INIT;

bool Write(uint8_t* at, const uint8_t* bytes, size_t n) {
  DWORD old = 0;
  if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return false;
  std::memcpy(at, bytes, n);
  VirtualProtect(at, n, old, &old);
  FlushInstructionCache(GetCurrentProcess(), at, n);
  return true;
}

bool Apply(bool on) {
  return Write(g_code + kFourth, on ? kFourthFixed : kFourthGame, sizeof kFourthGame) &&
         Write(g_code + kFirst, on ? kFirstFixed : kFirstGame, sizeof kFirstGame);
}

}  // namespace

bool Find() {
  uint8_t* code = aob::FindUnique(kIcon);
  const uint8_t* decide = aob::FindUnique(kDecide);
  if (!code || !decide) return false;
  if (std::strcmp(reinterpret_cast<const char*>(aob::Rel32(decide + 0x0E)), "IS_CIRCLE_DECIDE") != 0) return false;
  const uint8_t* option = aob::Rel32(decide + 0x36);
  // Las dos lecturas de la función tienen que ser esa opción.
  if (aob::Rel32(code + 0x19) != option || aob::Rel32(code + 0x36) != option) return false;
  g_code = code;
  return true;
}

bool Install(bool on, LogFn log) {
  if (!g_code) return false;
  g_log = log;
  if (on) {
    Enable(true);
    if (!g_on.load()) return false;
  }
  if (g_log)
    g_log("Fixes: botones de los remates en exe+0x%llX",
          static_cast<unsigned long long>(g_code - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
  return true;
}

void Enable(bool on) {
  if (!g_code) return;
  AcquireSRWLockExclusive(&g_lock);
  if (g_on.load() != on) {
    if (Apply(on)) {
      g_on.store(on);
    } else if (g_log) {
      g_log("Fixes: no se pudieron cambiar los iconos de los remates (%lu)", GetLastError());
    }
  }
  ReleaseSRWLockExclusive(&g_lock);
}

}  // namespace chainbuttons
