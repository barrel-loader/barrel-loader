// Cosas compartidas entre los módulos de FastLoader.
#pragma once
#include <cstdint>
#include <string>

#include "barrel.h"

namespace fl {

extern const BarrelAPI* g_api;
extern std::wstring g_ini;

#define LOG(...) ::fl::g_api->Log(__VA_ARGS__)

int IniInt(const wchar_t* key, int def);
uintptr_t Rva(const void* p);
bool Hook(void* target, void* detour, void** orig, const char* what);

// Cargada automática (autoload.cpp; la de Atelier Sophie, en autoload_sophie.cpp).
namespace autoload {
void InstallTracking();  // anotar el último slot cargado/guardado
void Install();          // entrar directo a esa partida, sin ver el título

void Record(int slot, const wchar_t* action);  // anota el slot en FastLoader_LastSave.ini
int PickSlot();                                // el slot que toca cargar, o -1
bool CanReadSlot(int slot);                    // su archivo se puede abrir y no está vacío

namespace sophie {
void InstallTracking();
void Install();
}  // namespace sophie
}  // namespace autoload

// "Now Loading" a la fuerza (loadingscreen.cpp, solo Atelier Sophie).
namespace loading {
void Install(bool skip);
void SetSkip(bool on);
}  // namespace loading

}  // namespace fl
