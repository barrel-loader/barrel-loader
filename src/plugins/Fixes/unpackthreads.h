// Los archivos comprimidos se abren con varios hilos (Firis y Sophie): ver unpackthreads.cpp.
#pragma once

namespace unpackthreads {

using LogFn = void (*)(const char* fmt, ...);

// Busca dónde abre el juego sus archivos comprimidos. false = este exe no lo
// tiene o no se reconoce; no se cambia nada.
bool Find();

// `on` = si empieza prendido. `times` = apuntar en el log cuánto tarda cada archivo grande.
// `chain` = si otra parte del plugin ya engancha donde se abren los archivos, se
// encadena ahí (y deja en `game` a quién llamar); false = nadie lo tiene.
using ChainFn = bool (*)(void* hook, void** game);
bool Install(bool on, LogFn log, bool times, ChainFn chain = nullptr);

// Se puede llamar con el juego andando, desde cualquier hilo: cuenta desde el
// siguiente archivo que se abra.
void Enable(bool on);

}  // namespace unpackthreads
