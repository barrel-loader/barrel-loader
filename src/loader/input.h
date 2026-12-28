// Entrada del menú (teclado, ratón, mando) y bloqueo de la del juego.
#pragma once
#include <windows.h>

#include <cstdint>

namespace barrel::input {

void InstallHooks();      // XInput y DirectInput; en un hilo propio
void AttachWindow(HWND);  // subclase de la ventana del juego (rueda, mensajes)

// Mientras sea true, el juego no ve teclado, ratón ni mando.
void SetBlocking(bool on);

// Combinación del mando que abre y cierra el menú (dos XINPUT_GAMEPAD_*; 0 =
// ninguna). Ver padcombo.h.
void SetPadCombo(uint16_t mask);
// true una vez por cada vez que se apretó con el menú cerrado.
bool TakePadCombo();

enum Button : uint32_t {
  kUp = 1 << 0, kDown = 1 << 1, kLeft = 1 << 2, kRight = 1 << 3,
  kAccept = 1 << 4, kBack = 1 << 5, kPrevPage = 1 << 6, kNextPage = 1 << 7,
  kClick = 1 << 8,
  kPadHeld = 1 << 9,   // cualquier botón del mando
  kPadCombo = 1 << 10, // la combinación de SetPadCombo
  kPadUsed = 1 << 11,  // se usó el mando este cuadro (botón o palanca)
};

struct State {
  uint32_t down = 0;     // lo que está apretado
  uint32_t pressed = 0;  // recién apretado (o repetido al mantener)
  int anyKey = 0;        // VK recién apretado (para opciones de tecla), 0 si ninguno
  bool mouseMoved = false;
  float mouseX = -1, mouseY = -1;  // en píxeles del backbuffer
  int wheel = 0;                   // muescas desde el cuadro anterior
  char typed[16] = {};             // en modo texto: letras/números/espacio recién apretados
  bool erase = false;              // en modo texto: Retroceso
};

// Lee todo una vez por cuadro. `hwnd` = ventana del juego; bbW/bbH = tamaño
// del backbuffer (para escalar el ratón).
State Poll(HWND hwnd, int bbW, int bbH);
// Olvida lo que estaba apretado al abrir el menú (para no tomarlo como recién apretado).
void ResetEdges(HWND hwnd);
bool AnythingHeld();  // alguna tecla del menú o cualquier botón del mando sigue apretado
bool KeyDown(int vk);
// Modo texto (búsqueda): letras, números, espacio y Retroceso escriben en
// vez de navegar; se navega con flechas, Enter, Esc, ratón y mando.
void SetTextMode(bool on);

}  // namespace barrel::input
