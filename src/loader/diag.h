#pragma once
#include <windows.h>
#include <unknwn.h>

#include "config.h"

namespace barrel::diag {

bool Enabled();
void Start(const Config& cfg);

// El menú usa las mismas funciones que mide diag (Present, XInput,
// DirectInput) y una sola instancia de MinHook no puede engancharlas dos
// veces: si el menú no pudo, diag le pasa cada llamada por aquí.
struct MenuHooks {
  void (*present)(void* swapchain);                 // antes de presentar (no en DXGI_PRESENT_TEST)
  void (*xinput)(DWORD pad, DWORD result, void* state);  // después de XInputGetState(Ex); XINPUT_STATE*
  void (*diState)(HRESULT hr, DWORD size, void* data);
  void (*diData)(HRESULT hr, DWORD* count);
};
void SetMenuHooks(const MenuHooks& h);  // solo cambia los campos no nulos

using DirectInput8Create_t = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
// Envuelve DirectInput8Create: mide la llamada y hookea la interfaz devuelta.
HRESULT DirectInput8Create(DirectInput8Create_t real, void* caller, HINSTANCE hinst, DWORD version,
                           REFIID riid, LPVOID* out, LPUNKNOWN outer);

}  // namespace barrel::diag
