// La tumba de la mamá de las gemelas: el tiro que le pega se regresa, y perder es en serio.
#pragma once
#include <cstddef>
#include <cstdint>

#include "base.h"

struct BarrelAPI;

namespace sg::grave {

enum Mode : int { kOriginal, kMother, kCemetery };  // la opción del F10, en ese orden

struct Game {
  const BarrelAPI* api = nullptr;
  uint8_t* text = nullptr;  // el código del exe
  size_t textSize = 0;
  int hill = -1;  // número del mapa de la colina (FIELDMAP_S14_T_HILL)
  float (*ray)(V3 from, V3 dir, float len) = nullptr;  // el del juego: distancia, o -1
};

// Busca lo que usa. Si falta algo, dispararle a una tumba no hace nada.
bool Init(const Game& game);

struct Shot {
  bool judged = false;  // va en la colina, con la opción prendida: vale lo de abajo
  bool deadly = false;
  bool hit = false;  // topó con algo
  float dist = 0;    // de `from` a donde se detiene
};
// A dónde llega un tiro y si se paga con la vida. `her`: dónde está parada.
Shot Judge(int mode, V3 her, V3 from, V3 dir, float range);

// Distancia a la primera tumba o barda, o -1. Para que la cámara no quede adentro de una.
float Clear(V3 from, V3 dir, float len);

void Cry();       // su voz al caer
void Defeat();    // la derrota de batalla: FMStateNormal la recoge en este mismo cuadro
bool Taken();     // ya la recogió
void TakeBack();  // nadie la recogió: se quita

}  // namespace sg::grave
