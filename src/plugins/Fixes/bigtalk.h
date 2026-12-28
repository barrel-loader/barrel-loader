// Hablar con personajes grandes, como las vacas (solo Firis).
#pragma once

namespace bigtalk {

using LogFn = void (*)(const char* fmt, ...);

// Busca la revisión de distancia para hablar. false = este exe no la tiene o
// no se reconoce; no se cambia nada.
bool Find();

// Engancha la revisión. `on` = si empieza prendido. MinHook ya debe estar
// inicializado.
bool Install(bool on, LogFn log);

// Se puede llamar con el juego andando, desde cualquier hilo.
void Enable(bool on);

}  // namespace bigtalk
