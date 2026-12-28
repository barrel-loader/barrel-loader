// Atelier Sophie DX: la gente, los enemigos y los objetos salen todos juntos, sin alargar la carga.
// Ver nopopin.cpp.
#pragma once

namespace nopopin {

using LogFn = void (*)(const char* fmt, ...);

// Busca el cambio de mapa, los fundidos y las listas de personajes. false = este
// exe no los tiene como se esperan; no se toca nada.
bool Find();

// `on` = si empieza prendido. En `gameDir` (la carpeta del juego, con \ al final)
// queda SophieFixes-gente.txt: lo que pidió la gente de cada mapa.
bool Install(bool on, LogFn log, const wchar_t* gameDir);

// Quien también necesite pasar por la lectura de cada archivo (Read): `hook` se llama
// en lugar de la del juego y en `game` queda la que seguía. false = no está enganchada.
bool ChainRead(void* hook, void** game);

// Prenderlo vale desde el siguiente mapa o fundido; apagarlo, desde el siguiente cuadro.
void Enable(bool on);

}  // namespace nopopin
