// En los menús, el puntero deja de estorbar mientras usas teclas, control o
// rueda. Ver menumouse.cpp.
#pragma once

namespace menumouse {

bool Find();
bool Install(bool on, void (*log)(const char*, ...));
void Enable(bool on);

}  // namespace menumouse
