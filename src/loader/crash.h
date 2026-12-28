#pragma once
#include <string>

namespace barrel::crash {

// Si el juego truena, deja barrel\crashes\<fecha>\ con un reporte en texto, una
// copia de BarrelLoader.log y un volcado de memoria. Va después de MH_Initialize
// y antes de cargar los plugins.
void Install(const std::wstring& gameDir, const std::wstring& ini);

}  // namespace barrel::crash
