// Buscar los archivos de un personaje sin recorrer todos los del juego (Firis): ver filesearch.cpp.
#pragma once

namespace filesearch {

using LogFn = void (*)(const char* fmt, ...);

// Busca la función del juego que lista archivos. false = este exe no la tiene o
// no se reconoce; no se cambia nada.
bool Find();

// `on` = si empieza prendido. `samples` = tomar muestras del hilo principal cuando
// se preparen personajes (ver loadprofile.cpp).
bool Install(bool on, LogFn log, bool samples);

// Se puede llamar con el juego andando, desde cualquier hilo.
void Enable(bool on);

}  // namespace filesearch
