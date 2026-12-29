// Qué destinos de MapSelector no tienen mapa: el modelo que les da la tabla
// de mapas del juego no está en ningún lado (ni en los PAK, ni suelto en
// Data\, ni en un Barrel Mod activo). Viajar ahí deja la pantalla de carga
// para siempre o truena (Tailor en Lydie, los EX_POINT sin modelo).
#pragma once
#include <string>
#include <vector>

namespace mapfiles {

using Log_t = void (*)(const char* fmt, ...);

// Un valor por id de mapa (índice de FIELDMAP_*): true = no hay mapa. Vacío si
// no se pudo saber (tabla o PAK que no cuadran): entonces no se avisa nada.
// `readMods`: el loader de ese juego aplica [Maps] de los mod.ini.
std::vector<bool> Missing(const char* const* tags, int count, const std::wstring& gameDir, const std::wstring& ini,
                          bool readMods, Log_t log);

}  // namespace mapfiles
