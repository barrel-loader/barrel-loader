// El aviso de materiales conseguidos (la fila de íconos), con las pistolas afuera.
#pragma once

namespace sg::notice {

// Busca lo que usa. Si falta algo, el aviso se queda como lo pone el juego.
bool Init();

// Cada cuadro de FMStateNormal (hilo del juego). `shoulder`: la cámara no es la del juego.
void Update(bool shoulder);

}  // namespace sg::notice
