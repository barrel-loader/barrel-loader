// Los enemigos enojados brincan lo corto que tienen enfrente, con un ataque suyo.
#pragma once
#include <atomic>
#include <cstdint>

#include "base.h"

struct BarrelAPI;

namespace sg::leap {

struct Game {
  const BarrelAPI* api = nullptr;
  void** brain = nullptr;            // vtable de FMBrainEnemy
  void** enemy = nullptr;            // vtable de FMEnemy
  uint8_t* const* npcMgr = nullptr;  // administrador de personajes del campo
  uint8_t* const* player = nullptr;  // la jugadora (FMPlayer)
  uint32_t charaNumber = 0;          // campo del modelo: su número de personaje
  bool (*setSlot)(void** slot, void* value) = nullptr;
  // Primer choque con lo que diga la máscara: dónde y hacia dónde ve esa cara.
  bool (*ray)(V3 from, V3 dir, float len, uint32_t mask, V3* at, V3* normal) = nullptr;
  uint8_t* (*action)(uint8_t* model, int id) = nullptr;  // de action_dope_list.xml, o null
  const char* (*script)(uint8_t* enemy) = nullptr;       // con el que persigue
  bool (*angry)(const uint8_t* brain) = nullptr;
  void (*angryIcon)(uint8_t* enemy) = nullptr;
  const std::atomic<bool>* on = nullptr;  // la opción del F10
};

// Busca lo que usa y cambia las vtables. Si falta algo nadie brinca.
bool Init(const Game& game);
void Forget();  // otro mapa, o empezó la batalla

}  // namespace sg::leap
