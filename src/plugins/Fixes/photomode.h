// Atelier Sophie: el modo Fotos abre más rápido. El juego carga los movimientos
// de todo el grupo de uno en uno, con la pantalla en negro; aquí se piden todos
// juntos desde que empieza a oscurecer. Siempre prendido, sin opción. Ver photomode.cpp.
#pragma once

namespace photomode {

bool Find();
bool Install(void (*log)(const char*, ...));

}  // namespace photomode
