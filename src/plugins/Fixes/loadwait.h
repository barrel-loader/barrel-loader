// "Load Game" en el título de Atelier Sophie DX: sin la espera fija. Ver loadwait.cpp.
#pragma once

namespace loadwait {

using LogFn = void (*)(const char* fmt, ...);
using NowFn = double (*)();

// Busca el título y la ventana de carga. false = este exe no los tiene; no se toca.
bool Find(LogFn log);

// Siempre puesto: es un arreglo, sin opción.
bool Install(LogFn log, NowFn now);

// Firis y Lydie & Suelle: el mismo arreglo, puesto en la ventana de carga. Siempre puesto.
bool InstallWindowOnly(LogFn log);
// Firis: "NowLoading" ya no se enciende a la fuerza al entrar con una partida, y Save y Load
// dentro del juego abren la lista en cuanto termina de oscurecer (antes 1.5 s fijos).
bool InstallFirisWaits(LogFn log);
// Lydie & Suelle: solo lo de "NowLoading". Su menú de Save y Load ya espera lo que dura el fundido.
bool InstallLydieWaits(LogFn log);

}  // namespace loadwait
