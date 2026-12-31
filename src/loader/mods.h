// Barrel Mods: archivos sueltos en barrel\mods\<mod>\ que el juego lee como
// si vinieran de sus PAK. Los PAK nunca se tocan.
#pragma once
#include <string>

namespace barrel::mods {

// Lee barrel\mods\, registra un interruptor por mod en el menú y engancha la
// búsqueda en el índice de los PAK y la apertura de archivos del exe. Va
// antes de cargar los plugins.
void Init(const std::wstring& gameDir, const std::wstring& iniPath);

// Un interruptor por mod en el menú, salvo los que tomó un plugin. Va después
// de cargar los plugins.
void AddSwitches();

// BarrelAPI::SetModEnabled.
bool SetEnabled(const char* mod, bool enabled);

// [Mod] Version del mod.ini; vacía si no trae.
std::string Version(const std::string& mod);

}  // namespace barrel::mods
