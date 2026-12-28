#pragma once
#include <windows.h>

#include <string>
#include <vector>

struct BarrelAPI;

namespace barrel::plugins {

// Carga todos los .dll/.asi de `dir` en orden alfabético. Un archivo que ya
// se cargó de otra carpeta (mismo nombre) se salta.
void LoadAll(const std::wstring& dir, const BarrelAPI* api);

// Nombres (sin extensión) de los plugins que se cargaron, en orden.
const std::vector<std::string>& Loaded();

// Los mismos, con su módulo (para el reporte de crasheos).
struct Module {
  std::string name;
  HMODULE module;
};
const std::vector<Module>& Modules();

}  // namespace barrel::plugins
