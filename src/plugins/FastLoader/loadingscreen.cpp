// SkipForcedLoading — la pantalla de "Now Loading" que Atelier Sophie DX enseña
// a la fuerza.
//
// Un hilo del juego vigila cuánto lleva sin dibujarse un cuadro y, al pasar de
// 1 segundo, enseña "Now Loading". Así funciona al cambiar de zona. Pero al
// entrar al campo (al cargar una partida o al salir del mapa del mundo) y al
// entrar al mapa del mundo, el juego la enciende él mismo, tarde lo que tarde
// la carga, y no sigue hasta que ya se está viendo.
//
// Aquí esas entradas siguen la misma regla que las demás: solo se deja al hilo
// vigilando, con la cuenta de siempre.
#include <windows.h>

#include <atomic>

#include "aob.h"
#include "common.h"

namespace fl::loading {
namespace {

using Force_t = void(__fastcall*)(void* screen);
using Watch_t = void(__fastcall*)(void* screen, bool on, bool restart);
Force_t g_origForce = nullptr;
Watch_t g_watch = nullptr;
std::atomic<bool> g_skip{false};

void __fastcall Force(void* screen) {
  if (!g_skip) {
    g_origForce(screen);
    return;
  }
  g_watch(screen, true, true);  // si ya vigilaba, no cambia nada: la cuenta sigue
  LOG("FastLoader: \"Now Loading\" a la fuerza: no se enseña (sale sola si la carga pasa de 1 segundo)");
}

}  // namespace

void SetSkip(bool on) { g_skip = on; }

void Install(bool skip) {
  g_skip = skip;
  // Forzar(pantalla): segundos sin cuadros = 2.0; si no vigilaba, empieza; y
  // espera con Sleep(1) a que [pantalla+15] diga que ya se está dibujando.
  uint8_t* force = aob::FindUnique(
      "48 89 5C 24 08 57 48 83 EC 20 F3 0F 10 0D ?? ?? ?? ?? 48 8B F9 48 83 C1 08 E8 ?? ?? ?? ?? 80 7F ?? 00 75 ?? "
      "0F 57 C9 48 8D 4F 08 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D0 48 8D 4F 08 E8 ?? ?? ?? ?? B2 01 48 8D 4F 08 "
      "E8 ?? ?? ?? ?? 33 DB 38 5F ?? 75");
  // Vigilar(pantalla, sí/no, empezar la cuenta de cero).
  uint8_t* watch = aob::FindUnique(
      "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 80 79 ?? 00 41 0F B6 F0 48 8B F9 74 ?? 84 D2 75 ?? 33 DB 38 59 ??");
  // Las dos miran las mismas banderas: vigilando y dibujando.
  if (!force || !watch || force[0x20] != watch[0x11] || force[0x50] != watch[0x24]) {
    LOG("FastLoader: SkipForcedLoading: no se encontró la pantalla de carga (%p, %p), se deja como el juego", force,
        watch);
    return;
  }
  g_watch = reinterpret_cast<Watch_t>(watch);
  if (Hook(force, reinterpret_cast<void*>(&Force), reinterpret_cast<void**>(&g_origForce), "Now Loading a la fuerza"))
    LOG("FastLoader: SkipForcedLoading %s (exe+0x%llX, vigilar exe+0x%llX)", skip ? "activo" : "listo, apagado",
        static_cast<unsigned long long>(Rva(force)), static_cast<unsigned long long>(Rva(watch)));
}

}  // namespace fl::loading
