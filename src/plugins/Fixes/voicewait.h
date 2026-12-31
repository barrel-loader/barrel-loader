// Lydie & Suelle: cambiar de voz ya no detiene el juego 100 ms (los gritos al
// atacar en el campo). Es un error del juego: va siempre prendido, sin opción.
// Ver voicewait.cpp.
#pragma once

namespace voicewait {

bool Find();
bool Install(void (*log)(const char*, ...));

}  // namespace voicewait
