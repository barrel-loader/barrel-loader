// Cursor del mapa del mundo de Atelier Sophie DX a la misma velocidad con
// cualquier FPS (como a 60). Ver mapcursor.cpp.
#pragma once

namespace mapcursor {

// Busca el cursor y lo arregla. false = este exe no lo tiene o no se
// reconoce (no se cambia nada).
bool Install(void (*log)(const char*, ...), bool on);

// Prende o apaga el arreglo con el juego andando.
void Enable(bool on);

}  // namespace mapcursor
