// Varios plugins dentro de una sola DLL.
//
// Cada parte conserva su código y su propio Init (su BarrelPluginInit, con
// otro nombre: ver barrel_part() en CMakeLists.txt) y sus claves de siempre en
// BarrelLoader.ini. Aquí se le da una copia de la API que junta todas sus
// opciones en un mismo apartado del menú.
#pragma once
#include <cstring>

#include "barrel.h"

namespace bundle {

constexpr uint32_t kFiris = 1u << BARREL_GAME_FIRIS;
constexpr uint32_t kLydie = 1u << BARREL_GAME_LYDIE;
constexpr uint32_t kSophie = 1u << BARREL_GAME_SOPHIE;
constexpr uint32_t kTrilogy = kFiris | kLydie | kSophie;

struct Part {
  BarrelPluginInit_t init;
  uint32_t games;     // en los demás juegos ni se llama
  const char* group;  // título de sección en el menú, o nullptr
  const char* label;  // nombre de su opción, o nullptr = el que trae
  const char* about;  // texto del panel derecho para esa opción, o nullptr
};

inline const BarrelAPI* g_real = nullptr;
inline BarrelAPI g_api{};
inline const char* g_plugin = nullptr;
inline const Part* g_part = nullptr;

inline int AddOption(const BarrelOption* in) {
  if (!in) return -1;
  BarrelOption o{};
  std::memcpy(&o, in, in->size < sizeof o ? in->size : sizeof o);
  o.size = sizeof o;
  o.plugin = g_plugin;
  if (g_part && g_part->group) o.group = g_part->group;
  if (g_part && g_part->label) o.label = g_part->label;
  const int id = g_real->AddOption(&o);
  if (id >= 0 && g_part && g_part->about && BarrelHasOptionDescription(g_real))
    g_real->SetOptionDescription(id, g_part->about);
  return id;
}

// La descripción del apartado la da quien junta las partes.
inline void SetPluginDescription(const char*, const char*) {}

inline bool Begin(const BarrelAPI* api, const char* plugin, const char* description) {
  if (!api || !BarrelHasGame(api)) return false;
  g_real = api;
  g_plugin = plugin;
  std::memcpy(&g_api, api, api->size < sizeof g_api ? api->size : sizeof g_api);
  g_api.size = api->size < sizeof g_api ? api->size : static_cast<uint32_t>(sizeof g_api);
  g_api.AddOption = &AddOption;
  g_api.SetPluginDescription = &SetPluginDescription;
  api->SetPluginDescription(plugin, description);
  return true;
}

inline void Run(const Part& part) {
  if (!(part.games & (1u << g_real->game))) return;
  g_part = &part;
  part.init(&g_api);
  g_part = nullptr;
}

template <size_t N>
void RunAll(const Part (&parts)[N]) {
  for (const Part& p : parts) Run(p);
}

}  // namespace bundle
