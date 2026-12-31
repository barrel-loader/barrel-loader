// Atelier Lydie & Suelle DX: pide los archivos de los personajes de cada zona
// mientras se carga su mapa, no uno por uno al final (ver earlychars.cpp).
#pragma once

namespace earlychars {

using LogFn = void (*)(const char* fmt, ...);

bool Find();
bool Install(bool on, LogFn log, const wchar_t* gameDir);
void Enable(bool on);

}  // namespace earlychars
