// Los botones de los remates en cadena (solo Firis): ver chainbuttons.cpp.
#pragma once

namespace chainbuttons {

using LogFn = void (*)(const char* fmt, ...);

// Busca dónde se escoge el icono de cada personaje. false = este exe no lo
// tiene o no se reconoce; no se cambia nada.
bool Find();

// `on` = si empieza prendido.
bool Install(bool on, LogFn log);

// Se puede llamar con el juego andando, desde cualquier hilo.
void Enable(bool on);

}  // namespace chainbuttons
