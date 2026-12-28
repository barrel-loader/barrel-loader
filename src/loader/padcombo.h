// Combinación de dos botones del mando para abrir el menú (Select + Start, o
// los dos sticks).
//
// Cada botón solo puede hacer algo en el juego, y casi nunca se aprietan los dos en el mismo cuadro. Por eso el primero se
// le esconde al juego un momento (kWaitMs):
//   - llega el otro: es la combinación; el juego no ve ninguno hasta soltarlos.
//   - se suelta antes: era un toque normal; se le enseña al juego un instante.
//   - sigue apretado: el juego lo ve desde ahí, como siempre.
// Sin estado global y sin Windows de más, para probarla aparte
// (tests/padcombo_test.cpp).
#pragma once
#include <cstdint>

namespace barrel::input {

class PadCombo {
 public:
  static constexpr uint64_t kWaitMs = 120;   // lo que se espera al segundo botón
  static constexpr uint64_t kReplayMs = 60;  // lo que dura el toque que se repone (2 cuadros a 30 FPS)

  // Lo que el juego debe ver. `mask` = los dos botones (0 = apagada). `*opened`
  // queda en true solo en la lectura en la que se completa la combinación.
  uint16_t Filter(uint16_t mask, uint16_t buttons, uint64_t now, bool* opened) {
    *opened = false;
    if (mask != mask_) {
      mask_ = mask;
      Set(kIdle, now);
    }
    if (!mask) return buttons;
    const uint16_t held = buttons & mask;
    if (held == mask && state_ != kHidden) {
      Set(kHidden, now);
      *opened = true;
    }
    switch (state_) {
      case kIdle:
        if (!held) return buttons;
        first_ = held;
        Set(kWaiting, now);
        break;
      case kWaiting:
        if (!held) Set(kReplay, now);
        else if (now - since_ >= kWaitMs) Set(kPassing, now);
        break;
      case kReplay:
        if (now - since_ >= kReplayMs) {
          Set(kIdle, now);
          if (held) {  // otro toque, muy seguido
            first_ = held;
            Set(kWaiting, now);
          }
        }
        break;
      case kPassing:
      case kHidden:
        if (!held) Set(kIdle, now);
        break;
    }
    const uint16_t rest = static_cast<uint16_t>(buttons & ~mask);
    switch (state_) {
      case kReplay: return static_cast<uint16_t>(rest | first_);
      case kPassing: return buttons;
      default: return rest;
    }
  }

  // Mientras el menú tiene el mando: al soltarlo, lo que siga apretado no cuenta.
  void Reset(uint16_t mask, uint16_t buttons, uint64_t now) {
    mask_ = mask;
    Set((buttons & mask) ? kHidden : kIdle, now);
  }

  // Cuántas veces cambió lo que se enseña. Se suma a dwPacketNumber: el juego
  // podría saltarse una lectura con el mismo número, y aquí cambia sin que el
  // mando haya mandado nada.
  uint32_t changes() const { return changes_; }

 private:
  enum S { kIdle, kWaiting, kReplay, kPassing, kHidden };
  void Set(S s, uint64_t now) {
    if (s != state_) ++changes_;
    state_ = s;
    since_ = now;
  }
  S state_ = kIdle;
  uint64_t since_ = 0;
  uint32_t changes_ = 0;
  uint16_t mask_ = 0, first_ = 0;
};

}  // namespace barrel::input
