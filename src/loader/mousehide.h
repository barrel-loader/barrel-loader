// El puntero deja de elegir filas mientras te mueves con teclas, control o
// rueda, y vuelve a hacerlo cuando el ratón se mueve de verdad. Siempre se ve:
// escondido no se sabía dónde había quedado. Los clics cuentan siempre. Lo mismo que MenuMouseFix hace
// en los menús del juego (src/plugins/Fixes/menumouse.cpp).
#pragma once

namespace barrel::input {

struct MouseHide {
  static constexpr int kMovePx = 8;                    // un empujoncito no cuenta
  static constexpr int kMoveWheelPx = 12;              // después de la rueda
  static constexpr unsigned long long kWheelMs = 150;  // tras cada paso de la rueda no cuenta nada
  static constexpr unsigned long long kIdleMs = 300;  // quieto este rato: se empieza a contar otra vez

  bool hidden = false;
  int ax = 0, ay = 0;  // desde dónde se cuenta
  int lx = 0, ly = 0;
  unsigned long long movedAt = 0, quietUntil = 0;
  int need = kMovePx;

  // Una vez por cuadro. `keys` = este cuadro se usó una dirección del teclado o
  // del control; `wheel` = giró la rueda. true = el puntero cuenta.
  bool Update(int x, int y, bool keys, bool wheel, unsigned long long now) {
    if (keys || wheel) {
      hidden = true;
      need = wheel ? kMoveWheelPx : kMovePx;
      quietUntil = wheel ? now + kWheelMs : 0;
    }
    if (keys || (hidden && now < quietUntil)) {
      ax = lx = x, ay = ly = y;
      movedAt = now;
      return false;
    }
    if (!hidden) return true;
    if (x != lx || y != ly) {
      lx = x, ly = y;
      movedAt = now;
    } else if (now - movedAt > kIdleMs) {
      ax = x, ay = y;
    }
    const int dx = x - ax, dy = y - ay;
    if (dx * dx + dy * dy >= need * need) hidden = false;
    return !hidden;
  }
};

}  // namespace barrel::input
