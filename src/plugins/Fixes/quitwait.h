// Atelier Lydie & Suelle DX: cerrar el juego no espera a hilos de carga que ya
// terminaron (ver quitwait.cpp).
#pragma once

namespace quitwait {

using LogFn = void (*)(const char* fmt, ...);

bool Find();
bool Install(LogFn log);
// El juego ya decidió cerrarse: sus hilos de carga terminan en cuanto despiertan.
bool Quitting();

}  // namespace quitwait
