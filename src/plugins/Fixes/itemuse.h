// El control vuelve después de usar un objeto en el campo (solo Lydie & Suelle).
#pragma once

namespace itemuse {

// Busca las clases de la reacción. false = este exe no las tiene o no se
// reconocen; no se cambia nada.
bool Find();

// Engancha. `on` = si empieza prendido. MinHook ya debe estar inicializado.
bool Install(bool on, void (*log)(const char*, ...));

// Se puede llamar con el juego andando, desde cualquier hilo.
void Enable(bool on);

}  // namespace itemuse
