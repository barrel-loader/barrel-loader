#include "plugins.h"

#include <windows.h>

#include <algorithm>
#include <vector>

#include "barrel.h"
#include "log.h"
#include "options.h"

namespace barrel::plugins {
namespace {

std::vector<std::string> g_loaded;
std::vector<Module> g_modules;
std::vector<std::wstring> g_loadedFiles;  // nombres de archivo ya cargados (de otra carpeta)

bool HasPluginExt(const wchar_t* name) {
  const wchar_t* dot = wcsrchr(name, L'.');
  return dot && (_wcsicmp(dot, L".dll") == 0 || _wcsicmp(dot, L".asi") == 0);
}

// "Modern Features" y "ModernFeatures" son el mismo.
std::string Key(const std::string& name) {
  std::string k;
  for (char c : name)
    if (c != ' ') k += static_cast<char>(tolower(static_cast<unsigned char>(c)));
  return k;
}

struct Named {
  std::string key, version;
  bool file;  // por nombre de archivo: gana sobre el que solo puso una opción en otro mod
};
std::vector<Named> g_versions;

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
    const std::string version = FileVersion(m);
    g_versions.push_back({Key(stem), version, true});
    const size_t before = options::All().size();
    if (init) init(api);
    const auto& opts = options::All();
    for (size_t i = before; i < opts.size(); ++i) g_versions.push_back({Key(opts[i].plugin), version, false});
    log::Write("plugins: cargado %ls %s en %p (%.2f ms%s)", name.c_str(),
               version.empty() ? "sin versión" : ("v" + version).c_str(), static_cast<void*>(m),
               log::NowMs() - t0, init ? ", BarrelPluginInit llamado" : "");
  }
}

const std::vector<std::string>& Loaded() { return g_loaded; }
const std::vector<Module>& Modules() { return g_modules; }

std::string FileVersion(HMODULE m) {
  HRSRC r = FindResourceW(m, MAKEINTRESOURCEW(VS_VERSION_INFO), RT_VERSION);
  HGLOBAL g = r ? LoadResource(m, r) : nullptr;
  const auto* p = g ? static_cast<const uint8_t*>(LockResource(g)) : nullptr;
  if (!p) return {};
  const size_t size = SizeofResource(m, r);
  // VS_FIXEDFILEINFO va alineado a 4 después del nombre "VS_VERSION_INFO".
  for (size_t at = 0; at + sizeof(VS_FIXEDFILEINFO) <= size; at += 4) {
    VS_FIXEDFILEINFO f;
    memcpy(&f, p + at, sizeof f);
    if (f.dwSignature != VS_FFI_SIGNATURE) continue;
    char s[48];
    snprintf(s, sizeof s, "%u.%u.%u", HIWORD(f.dwFileVersionMS), LOWORD(f.dwFileVersionMS), HIWORD(f.dwFileVersionLS));
    return s;
  }
  return {};
}

std::string Version(const std::string& mod) {
  const std::string key = Key(mod);
  for (const bool file : {true, false})
    for (const auto& v : g_versions)
      if (v.file == file && v.key == key) return v.version;
  return {};
}

}  // namespace barrel::plugins
