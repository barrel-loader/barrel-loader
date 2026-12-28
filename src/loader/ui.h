// Menú de Barrel Loader dentro del juego: se dibuja en Present con las
// texturas del juego y deja cambiar las opciones de los plugins en vivo.
#pragma once
#include <string>

struct BarrelItemPage;

namespace barrel::ui {

// Engancha Present (en un hilo) y registra las opciones del propio menú.
void Init(const std::wstring& gameDir, const std::wstring& iniPath);

bool IsOpen();

// API: una página de objetos (ver BarrelItemPage).
bool AddItemPage(const BarrelItemPage* page);

}  // namespace barrel::ui
