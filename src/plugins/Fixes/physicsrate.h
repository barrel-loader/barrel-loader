// Firis y Lydie & Suelle: la ropa y el pelo se mueven a cualquier FPS como a 30.
// Es un error del juego: va siempre prendido, sin opción. Ver physicsrate.cpp.
#pragma once

namespace physicsrate {

bool Find();
bool Install(void (*log)(const char*, ...));

}  // namespace physicsrate
