// Barrel Mods: archivos sueltos en barrel\mods\<mod>\ que el juego lee como
// si vinieran de sus PAK. Los PAK nunca se tocan.
#pragma once
#include <string>

namespace barrel::mods {

// Lee barrel\mods\, registra un interruptor por mod en el menú y engancha la
// búsqueda en el índice de los PAK y la apertura de archivos del exe. Va
// antes de cargar los plugins.
void Init(const std::wstring& gameDir, const std::wstring& iniPath);

}  // namespace barrel::mods
