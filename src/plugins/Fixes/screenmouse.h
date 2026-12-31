// El ratón en las pantallas donde el juego no lo prende (por ahora el
// Dressing Room de Lydie & Suelle). Es un error del juego: va siempre
// prendido, sin opción. Ver screenmouse.cpp.
#pragma once

namespace screenmouse {

bool Find();
bool Install(void (*log)(const char*, ...));

}  // namespace screenmouse
