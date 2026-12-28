// Lectura (solo lectura) de archivos del juego: PAK de Gust y texturas g1t.
#pragma once
#include <dxgiformat.h>

#include <cstdint>
#include <string>
#include <vector>

namespace barrel::gamefiles {

// Busca `name` (ruta interna, p. ej. "\Data\x64\Res_EN\ui\a18_window.g1t",
// sin distinguir mayúsculas) en los PAK `paks` y lo lee completo.
bool ReadFromPaks(const std::vector<std::wstring>& paks, const char* name, std::vector<uint8_t>* out);

struct Texture {
  DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
  uint32_t width = 0, height = 0;
  const uint8_t* data = nullptr;  // primer mip, dentro del buffer del g1t
  uint32_t pitch = 0;             // bytes por fila (de bloques, en formatos BC)
  size_t size = 0;
};

// Las texturas del g1t (las que tengan formato conocido; las demás quedan
// con format UNKNOWN). Apuntan dentro de `g1t`.
std::vector<Texture> ParseG1t(const std::vector<uint8_t>& g1t);

}  // namespace barrel::gamefiles
