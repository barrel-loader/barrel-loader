// Búsqueda de patrones de bytes (AOB) en el .text del exe.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace aob {

// Patrón estilo "48 8B ?? 0F": bytes en hex separados por espacio, "??" = comodín.
// Devuelve la única coincidencia en `.text` del módulo principal, o nullptr si
// no hay ninguna o hay más de una (en ese caso no se adivina).
uint8_t* FindUnique(const char* pattern, size_t* count = nullptr);

// Todas las coincidencias en `.text` (para cuando hay varias y se elige luego).
std::vector<uint8_t*> FindAll(const char* pattern);

// Igual, pero solo en [from, from + len).
uint8_t* FindIn(uint8_t* from, size_t len, const char* pattern);

// Cuántos `call rel32` (E8) del .text apuntan a `target` (0 = código muerto).
size_t CountCallsTo(const void* target);

// Destino de un rel32 (call/jmp/lea rip-relativo): `at` apunta al disp32 y
// `next` es el número de bytes que siguen al disp32 hasta el fin de la instrucción.
inline uint8_t* Rel32(const uint8_t* at, int next = 0) {
  int32_t d;
  std::memcpy(&d, at, 4);
  return const_cast<uint8_t*>(at) + 4 + next + d;
}

}  // namespace aob
