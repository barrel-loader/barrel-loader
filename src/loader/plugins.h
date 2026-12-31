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

// "1.2.0" del recurso de versión de una DLL ya cargada; vacía si no trae.
std::string FileVersion(HMODULE m);

// La de un mod de la lista del menú, por su nombre de archivo o por el que usó
// al registrar sus opciones; vacía si no se sabe.
std::string Version(const std::string& mod);

}  // namespace barrel::plugins
