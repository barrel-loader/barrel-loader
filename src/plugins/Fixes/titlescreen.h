// La pantalla de título de Atelier Sophie DX: el logo sin estirar.
// Ver titlescreen.cpp.
#pragma once

namespace titlescreen {

using LogFn = void (*)(const char* fmt, ...);

// Busca lo que lee el layout. false = este exe no lo tiene; no se toca.
bool Find();

// `on` = si empieza prendido.
bool Install(bool on, LogFn log);

// Vale para la próxima vez que se cargue la pantalla de título.
void Enable(bool on);

}  // namespace titlescreen
