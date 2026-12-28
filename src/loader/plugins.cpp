#include "plugins.h"

#include <windows.h>

#include <algorithm>
#include <vector>

#include "barrel.h"
#include "log.h"

namespace barrel::plugins {
namespace {

std::vector<std::string> g_loaded;
std::vector<Module> g_modules;
std::vector<std::wstring> g_loadedFiles;  // nombres de archivo ya cargados (de otra carpeta)

bool HasPluginExt(const wchar_t* name) {
  const wchar_t* dot = wcsrchr(name, L'.');
  return dot && (_wcsicmp(dot, L".dll") == 0 || _wcsicmp(dot, L".asi") == 0);
}

}  // namespace

void LoadAll(const std::wstring& dir, const BarrelAPI* api) {
  std::vector<std::wstring> names;
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
  if (h == INVALID_HANDLE_VALUE) {
    log::Write("plugins: carpeta %ls no existe o está vacía", dir.c_str());
    return;
  }
  do {
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && HasPluginExt(fd.cFileName))
      names.emplace_back(fd.cFileName);
  } while (FindNextFileW(h, &fd));
  FindClose(h);

  std::sort(names.begin(), names.end(), [](const std::wstring& a, const std::wstring& b) {
    return _wcsicmp(a.c_str(), b.c_str()) < 0;
  });
  log::Write("plugins: %zu encontrado(s) en %ls", names.size(), dir.c_str());

  for (const auto& name : names) {
    if (std::any_of(g_loadedFiles.begin(), g_loadedFiles.end(),
                    [&](const std::wstring& n) { return _wcsicmp(n.c_str(), name.c_str()) == 0; })) {
      log::Write("plugins: %ls ya se cargó de otra carpeta; se ignora la copia en %ls", name.c_str(), dir.c_str());
      continue;
    }
    g_loadedFiles.push_back(name);
    const std::wstring path = dir + L"\\" + name;
    const double t0 = log::NowMs();
    HMODULE m = LoadLibraryW(path.c_str());
    if (!m) {
      log::Write("plugins: ERROR al cargar %ls (Win32 error %lu)", name.c_str(), GetLastError());
      continue;
    }
    auto init = reinterpret_cast<BarrelPluginInit_t>(GetProcAddress(m, "BarrelPluginInit"));
    std::string stem;
    for (wchar_t c : name.substr(0, name.find_last_of(L'.'))) stem += c < 0x80 ? static_cast<char>(c) : '?';
    g_loaded.push_back(stem);
    g_modules.push_back({stem, m});  // antes de init: puede tronar ahí
    if (init) init(api);
    log::Write("plugins: cargado %ls en %p (%.2f ms%s)", name.c_str(), static_cast<void*>(m),
               log::NowMs() - t0, init ? ", BarrelPluginInit llamado" : "");
  }
}

const std::vector<std::string>& Loaded() { return g_loaded; }
const std::vector<Module>& Modules() { return g_modules; }

}  // namespace barrel::plugins
