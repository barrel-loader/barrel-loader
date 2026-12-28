// La pintura del mapa de cuadros, sin rayas a los lados (solo Lydie & Suelle).
//
// Cada uis_*.xml dice con resolution_hd en qué alto están sus medidas, y el
// juego las pasa a su pantalla de 1280x720 (medida * 720 / resolution_hd). Al
// hacer la versión DX, Gust cambió las medidas a 2160, pero en
// etc/uis_a19_artmap.xml solo corrigió el japonés: en inglés y chino (y en
// coreano, en PS4) sigue diciendo 1080. La pintura (3840x2160) queda en 2560x1440, el doble de
// su imagen, y lo que sobra se llena repitiendo la orilla: las rayas a la
// derecha y abajo del marco. La versión sin DX no las tiene.
//
// Las imágenes y las posiciones de los lugares son iguales en todos los
// idiomas, así que basta con leer esas pinturas como 2160, igual que en
// japonés. Si el archivo ya lo dice bien (un mod), no se cambia nada.
#include "artmap.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "aob.h"

namespace {

void (*g_log)(const char*, ...) = nullptr;

// Lee un <image> de un uis_*.xml: medidas, textura y demás.
using ReadImage_t = void (*)(void* self, void* list, void* element, int resolution);
using Attribute_t = const char* (*)(void* element, const char* name, const char* value);

uint8_t* g_target = nullptr;
ReadImage_t g_readImage = nullptr;
Attribute_t g_attribute = nullptr;
std::atomic<bool> g_told{false};

constexpr int kWrong = 1080;
constexpr int kRight = 2160;
constexpr char kPaintings[] = "ui/a19_artmap_bg";

bool IsMisread(void* element, int resolution) {
  if (resolution != kWrong || !element) return false;
  const char* texture = g_attribute(element, "texture", nullptr);
  if (!texture || std::strncmp(texture, kPaintings, sizeof kPaintings - 1)) return false;
  const char* area = g_attribute(element, "uvwh", nullptr);
  float x, y, w, h;
  return area && sscanf_s(area, "%f,%f,%f,%f", &x, &y, &w, &h) == 4 && h == kRight;
}

void HkReadImage(void* self, void* list, void* element, int resolution) {
  if (IsMisread(element, resolution)) {
    resolution = kRight;
    if (!g_told.exchange(true)) g_log("%s", FIXES_NAME ": pintura del mapa de cuadros leída a su tamaño (2160, no 1080)");
  }
  g_readImage(self, list, element, resolution);
}

}  // namespace

namespace artmap {

bool Find() {
  g_target = aob::FindUnique(
      "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 55 41 54 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC E0 00 00 00 "
      "45 8B E1 4D 8B F8 48 8B F9 E8");
  if (!g_target) return false;
  // Element->Attribute("texture"): lea rdx,"texture" / mov rcx,r15 / call.
  uint8_t* call = aob::FindIn(g_target, 0x100, "45 33 C0 48 8D 15 ?? ?? ?? ?? 49 8B CF E8 ?? ?? ?? ?? 48 85 C0");
  if (!call || std::strcmp(reinterpret_cast<const char*>(aob::Rel32(call + 6)), "texture")) return false;
  // Pasa las medidas a 720 con lo que recibió en r9d.
  if (!aob::FindIn(g_target, 0x700, "41 81 FC D0 02 00 00 7E")) return false;
  g_attribute = reinterpret_cast<Attribute_t>(aob::Rel32(call + 14));
  return true;
}

bool Install(void (*log)(const char*, ...)) {
  g_log = log;
  return MH_CreateHook(g_target, reinterpret_cast<void*>(&HkReadImage), reinterpret_cast<void**>(&g_readImage)) == MH_OK &&
         MH_EnableHook(g_target) == MH_OK;
}

}  // namespace artmap
