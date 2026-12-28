// Las letras de Atelier Sophie DX en inglés, con su forma normal: ver textwidth.cpp.
#pragma once

namespace textwidth {

using LogFn = void (*)(const char* fmt, ...);

// Cómo se ven. Los mensajes miden lo mismo en las tres que las arreglan.
enum Style { kOriginal, kCompact, kLikeFiris, kLikeLydie };

// Busca las funciones del juego. false = este exe no las tiene; no se toca.
bool Find();

bool Install(int style, LogFn log);

// Después de Install: false = solo hay kOriginal y kCompact.
bool HasSizes();

// Se puede llamar con el juego andando; vale para los textos que se armen después.
void SetStyle(int style);

}  // namespace textwidth
