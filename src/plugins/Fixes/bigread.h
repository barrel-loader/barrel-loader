// Los mapas grandes se leen del disco con varios hilos (Firis y Lydie): ver bigread.cpp.
#pragma once

namespace bigread {

using LogFn = void (*)(const char* fmt, ...);

// Busca dónde saca el juego un archivo de su PAK. false = este exe no lo tiene o
// no se reconoce; no se cambia nada.
bool Find();

// `gameDir` = la carpeta del juego, con \ al final.
bool Install(bool on, LogFn log, const wchar_t* gameDir);

// Se puede llamar con el juego andando, desde cualquier hilo.
void Enable(bool on);

}  // namespace bigread
