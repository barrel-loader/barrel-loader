// La pintura del mapa de cuadros, sin rayas a los lados (solo Lydie & Suelle).
#pragma once

namespace artmap {

// Busca la función del juego que lee cada imagen. false = no se reconoce; no
// se cambia nada.
bool Find();

// Engancha. MinHook ya debe estar inicializado.
bool Install(void (*log)(const char*, ...));

}  // namespace artmap
