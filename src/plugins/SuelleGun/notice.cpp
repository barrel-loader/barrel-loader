// El juego acomoda la fila sobre la cabeza de la jugadora al aparecer (0xB6060) y
// después solo le sigue la altura (0xB6580). Con su cámara ella está en el centro.
// Con la de apuntar está a la izquierda: la fila se sale de la pantalla, y si se
// guardan las pistolas se queda allá. Aquí la fila se pasa al centro.
// Las direcciones son solo referencia; todo sale de patrones.
#include "notice.h"

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstring>

#include "aob.h"

namespace sg::notice {
namespace {

template <class T>
T Rd(const void* p, size_t off) {
  T v;
  std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v);
  return v;
}

constexpr size_t kHudWindow = 0x38;  // "getItemWin"
constexpr size_t kWidth = 0x18, kItems = 0x20;      // ancho de un ícono; std::vector
constexpr size_t kItemX = 0x28, kItemHomeX = 0x30;  // donde va; el centro de la fila
constexpr float kCenter = 640;  // la pantalla del juego mide 1280 x 720

uint8_t* (*g_hud)() = nullptr;
bool g_shown = false, g_move = false;

}  // namespace

bool Init() {
  // La entrega de FMStateGetItem: hud = f(); aviso(hud+0x38, objetos, callado).
  uint8_t* give = aob::FindUnique("48 85 C0 74 17 44 0F B6 43 68 48 8B 53 38 48 8B 48 38 48 83 C4 20 5B E9");
  // La lista, el ancho y las posiciones, donde las usa el juego.
  if (!give || give[-5] != 0xE8 || !aob::FindUnique("48 8B 41 28 48 39 41 20 0F 84") ||
      !aob::FindUnique("F3 0F 10 55 18 F3 0F 10 5C 24 58") ||
      !aob::FindUnique("F3 0F 10 43 28 F3 0F 10 4B 2C F3 0F 5C 4B 34 48 8B 43 08"))
    return false;
  g_hud = reinterpret_cast<uint8_t* (*)()>(aob::Rel32(give - 4));
  return true;
}

void Update(bool shoulder) {
  uint8_t* hud = g_hud ? g_hud() : nullptr;
  uint8_t* window = hud ? Rd<uint8_t*>(hud, kHudWindow) : nullptr;
  uint8_t* const* it = window ? Rd<uint8_t* const*>(window, kItems) : nullptr;
  uint8_t* const* end = window ? Rd<uint8_t* const*>(window, kItems + 8) : nullptr;
  const bool shown = it && it < end;
  if (shown && !g_shown) g_move = shoulder;  // acaba de aparecer
  g_shown = shown;
  if (!shown || !g_move) return;
  const float home = kCenter - Rd<float>(window, kWidth) * 0.5f;
  for (; it < end; ++it) {
    uint8_t* item = *it;
    const float delta = item ? home - Rd<float>(item, kItemHomeX) : 0;
    if (!std::isfinite(delta) || std::fabs(delta) < 0.5f) continue;
    const float x = Rd<float>(item, kItemX) + delta;
    std::memcpy(item + kItemX, &x, sizeof x);
    std::memcpy(item + kItemHomeX, &home, sizeof home);
  }
}

}  // namespace sg::notice
