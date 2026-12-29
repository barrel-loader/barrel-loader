// Vencer de un tiro a los enemigos débiles, sin entrar a batalla.
#pragma once
#include <cstdint>

struct BarrelAPI;

namespace sg::defeat {

struct Game {
  const BarrelAPI* api = nullptr;
  uint8_t* hitCheck = nullptr;       // donde el juego revisa si le pegaste a un enemigo
  void** encount = nullptr;          // vtable de FMStateEncount
  void** monster = nullptr;          // vtable de BtlCharaMonster
  uint8_t* const* npcMgr = nullptr;  // administrador de personajes del campo
  uint8_t* const* player = nullptr;  // la jugadora (FMPlayer)
  bool (*setSlot)(void** slot, void* value) = nullptr;
};

// Busca lo que usa y cambia la vtable. Si falta algo no se vence a nadie así.
// Va antes de que alguien más enganche la entrada de FMStateEncount.
bool Init(const Game& game);

// Todo lo demás, desde la actualización de FMStateNormal (hilo del juego).

// Si cae de un tiro: grupo común y `levels` niveles o más por debajo del equipo.
bool Weak(uint8_t* enemy, int levels);

// Lo vence. Después de un true, este cuadro ya no le toca a FMStateNormal.
bool Start(uint8_t* enemy);

// Ya que desapareció: experiencia, dinero y objetos. True si abrió el estado de
// los objetos (igual, este cuadro ya no le toca a FMStateNormal).
bool Deliver();

bool Starting();          // se está abriendo su FMStateEncount
bool Active(double now);  // sigue desapareciendo

}  // namespace sg::defeat
