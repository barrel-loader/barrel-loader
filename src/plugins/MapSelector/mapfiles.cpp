// Ver mapfiles.h. Todo se lee al arrancar y solo para leer: el exe (ya en
// memoria), el índice de cada PACK*.PAK y los mod.ini de barrel\mods.
#include "mapfiles.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <unordered_set>

namespace mapfiles {
namespace {

std::string Lower(std::string s) {
  for (char& c : s) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (c == '/') c = '\\';
  }
  return s;
}

std::string Trim(const std::string& s) {
  const size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
  return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// --- la tabla de mapas del exe ---------------------------------------------
// Un arreglo en .rdata o .data, un registro por id (Firis 0x60 bytes; Lydie y
// Sophie 0x50), que empieza con el nombre del modelo (const char*). El juego
// lo copia al arrancar a la tabla que usa (y que el loader cambia con [Maps]).
// No hay patrón de código que lo nombre en los tres juegos: se reconoce por su
// forma, y solo vale si hay uno solo.

// Las secciones del exe con datos (para leer un texto sin salirse de ellas).
struct Range {
  uintptr_t from, to;
};
struct Image {
  uint8_t* base;
  std::vector<Range> data;
};

Image Exe() {
  Image img{reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)), {}};
  const auto* nt =
      reinterpret_cast<IMAGE_NT_HEADERS*>(img.base + reinterpret_cast<IMAGE_DOS_HEADER*>(img.base)->e_lfanew);
  const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
    const uintptr_t from = reinterpret_cast<uintptr_t>(img.base) + sec[i].VirtualAddress;
    img.data.push_back({from, from + std::min<size_t>(sec[i].Misc.VirtualSize, sec[i].SizeOfRawData)});
  }
  return img;
}

// Texto corto de letras, números, '_' y espacios (Sophie trae dos con espacios al final).
const char* Name(const Image& exe, const uint8_t* at) {
  uint64_t p;
  std::memcpy(&p, at, 8);
  for (const Range& r : exe.data) {
    if (p < r.from || p >= r.to) continue;
    const auto* s = reinterpret_cast<const char*>(p);
    for (uintptr_t i = 0; i < 64 && p + i < r.to; ++i) {
      const char c = s[i];
      if (!c) return i >= 3 ? s : nullptr;
      if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == ' ')) return nullptr;
    }
    return nullptr;
  }
  return nullptr;
}

// Iguales sin contar mayúsculas ni los espacios de las orillas; sin pedir memoria.
bool SameName(const char* a, const char* b) {
  auto trim = [](const char*& s) {
    while (*s == ' ' || *s == '\t') ++s;
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t')) --n;
    return n;
  };
  const size_t na = trim(a), nb = trim(b);
  return na == nb && _strnicmp(a, b, na) == 0;
}

std::vector<std::string> ModelTable(const char* const* tags, int count, Log_t log) {
  const Image exe = Exe();
  const auto* nt =
      reinterpret_cast<IMAGE_NT_HEADERS*>(exe.base + reinterpret_cast<IMAGE_DOS_HEADER*>(exe.base)->e_lfanew);
  const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  std::vector<std::string> found;
  int hits = 0;
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
    const char* nm = reinterpret_cast<const char*>(sec[i].Name);
    if (strncmp(nm, ".rdata", 8) != 0 && strncmp(nm, ".data", 8) != 0) continue;
    uint8_t* from = exe.base + sec[i].VirtualAddress;
    const size_t len = std::min<size_t>(sec[i].Misc.VirtualSize, sec[i].SizeOfRawData);
    // Cada lugar se lee una sola vez; luego se cuenta cuántos registros válidos
    // hay seguidos desde ahí. (Revisar la tabla entera en cada lugar tardaba más
    // de 4 s en Lydie: el juego tiene muchas listas de textos.)
    std::vector<const char*> names(len / 8);
    for (size_t k = 0; k < names.size(); ++k) names[k] = Name(exe, from + k * 8);
    std::vector<int> run(names.size());
    for (const size_t stride : {size_t{0x50}, size_t{0x60}}) {
      const size_t need = stride * static_cast<size_t>(count);
      if (len < need) continue;
      const size_t step = stride / 8;
      for (size_t k = names.size(); k-- > 0;)
        run[k] = names[k] ? 1 + (k + step < names.size() ? run[k + step] : 0) : 0;
      for (size_t off = 0; off + need <= len; off += 8) {
        if (run[off / 8] < count) continue;
        uint8_t* t = from + off;
        int same = 0;
        for (int id = 0; id < count; ++id)
          if (tags[id] && SameName(names[off / 8 + step * id], tags[id] + 9)) ++same;
        if (same < count / 5) continue;
        if (++hits > 1) break;
        found.clear();
        for (int id = 0; id < count; ++id) found.push_back(Trim(names[off / 8 + step * id]));
        log("MapSelector: modelos de cada mapa en exe+0x%llX (%d de %d con el modelo de su nombre)",
            static_cast<unsigned long long>(t - exe.base), same, count);
      }
    }
  }
  if (hits != 1) {
    log("MapSelector: no encontré la tabla de modelos de los mapas (%d candidatas); no se avisa de mapas sin archivo",
        hits);
    return {};
  }
  return found;
}

// --- índice de los PAK -------------------------------------------------------
// Cabecera de 16 bytes (versión 0x20000, número de archivos, 0x10, flags) y
// luego una entrada por archivo: nombre[128], tamaño, clave[20], ... (Firis y
// Lydie 0xA8 bytes; Sophie 0xA0). El nombre va con XOR de la clave, si no es cero.

std::string PakName(const uint8_t* e) {
  const uint8_t* key = e + 132;
  bool keyed = false;
  for (int i = 0; i < 20; ++i) keyed = keyed || key[i];
  char s[129];
  for (int i = 0; i < 128; ++i) s[i] = static_cast<char>(keyed ? e[i] ^ key[i % 20] : e[i]);
  s[128] = 0;
  return s;
}

bool LooksLikePath(const std::string& s) {
  if (s.size() < 4 || s[0] != '\\') return false;
  for (char c : s)
    if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) >= 0x7F) return false;
  return true;
}

// Rutas "data\<plataforma>\field\..." en minúsculas.
void ReadPak(const std::wstring& path, std::unordered_set<std::string>* out, int* paks) {
  HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                         FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
  if (h == INVALID_HANDLE_VALUE) return;
  uint32_t head[4] = {};
  DWORD got = 0;
  if (ReadFile(h, head, sizeof head, &got, nullptr) && got == sizeof head && head[1] > 0 && head[1] < 1000000) {
    const size_t n = head[1];
    std::vector<uint8_t> index(n * 0xA8);
    DWORD want = static_cast<DWORD>(index.size());
    if (ReadFile(h, index.data(), want, &got, nullptr)) {
      index.resize(got);
      for (const size_t es : {size_t{0xA8}, size_t{0xA0}}) {
        if (index.size() < es * n) continue;
        const size_t probe = std::min<size_t>(n, 4);
        bool ok = true;
        for (size_t i = 0; i < probe && ok; ++i) ok = LooksLikePath(PakName(index.data() + es * i));
        if (!ok) continue;
        ++*paks;
        for (size_t i = 0; i < n; ++i) {
          std::string p = PakName(index.data() + es * i);
          if (!LooksLikePath(p)) continue;
          p = Lower(p.substr(1));
          const size_t a = p.find('\\'), b = a == std::string::npos ? a : p.find('\\', a + 1);
          if (b != std::string::npos && p.compare(0, a, "data") == 0 && p.compare(b, 7, "\\field\\") == 0)
            out->insert(p);
        }
        break;
      }
    }
  }
  CloseHandle(h);
}

std::vector<std::wstring> List(const std::wstring& pattern, bool dirs) {
  std::vector<std::wstring> r;
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
  if (h == INVALID_HANDLE_VALUE) return r;
  do {
    const bool dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if (dir != dirs || !wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    r.emplace_back(fd.cFileName);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  return r;
}

// --- Barrel Mods -------------------------------------------------------------
// Mismo orden y mismas reglas que el loader (mods.cpp): [BarrelMods] Order
// primero, luego en orden alfabético; [BarrelMods.List] apaga uno (=0).

std::vector<std::wstring> ActiveMods(const std::wstring& gameDir, const std::wstring& ini) {
  if (!GetPrivateProfileIntW(L"BarrelMods", L"Enabled", 1, ini.c_str())) return {};
  std::vector<std::wstring> names = List(gameDir + L"barrel\\mods\\*", true);
  std::sort(names.begin(), names.end(),
            [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
  wchar_t order[2048] = {};
  GetPrivateProfileStringW(L"BarrelMods", L"Order", L"", order, static_cast<DWORD>(std::size(order)), ini.c_str());
  size_t front = 0;
  std::wstring cur;
  for (const wchar_t* p = order;; ++p) {
    if (*p && *p != L',') {
      cur += *p;
      continue;
    }
    const size_t a = cur.find_first_not_of(L" \t"), b = cur.find_last_not_of(L" \t");
    if (a != std::wstring::npos) {
      const std::wstring want = cur.substr(a, b - a + 1);
      for (size_t i = front; i < names.size(); ++i)
        if (_wcsicmp(names[i].c_str(), want.c_str()) == 0) {
          std::rotate(names.begin() + front, names.begin() + i, names.begin() + i + 1);
          ++front;
          break;
        }
    }
    cur.clear();
    if (!*p) break;
  }
  std::vector<std::wstring> on;
  for (const auto& n : names)
    if (GetPrivateProfileIntW(L"BarrelMods.List", n.c_str(), 1, ini.c_str())) on.push_back(gameDir + L"barrel\\mods\\" + n);
  return on;
}

bool FileExists(const std::wstring& p) {
  const DWORD a = GetFileAttributesW(p.c_str());
  return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

}  // namespace

std::vector<bool> Missing(const char* const* tags, int count, const std::wstring& gameDir, const std::wstring& ini,
                          bool readMods, Log_t log) {
  std::vector<std::string> models = ModelTable(tags, count, log);
  if (models.empty()) return {};

  std::unordered_set<std::string> pak;
  int paks = 0;
  for (const wchar_t* dir : {L"Data\\", L""})
    for (const auto& f : List(gameDir + dir + L"PACK*.PAK", false)) ReadPak(gameDir + dir + f, &pak, &paks);
  if (pak.size() < 50) {
    log("MapSelector: no pude leer el índice de los PAK (%d PAK, %zu archivos de mapas); no se avisa de mapas sin "
        "archivo", paks, pak.size());
    return {};
  }
  // "x64" o "Win32", según lo que traigan los PAK.
  std::string plat = pak.begin()->substr(5);
  plat = plat.substr(0, plat.find('\\'));

  const std::vector<std::wstring> mods = ActiveMods(gameDir, ini);
  std::unordered_map<std::string, std::string> remap;  // tag en minúsculas -> modelo
  if (readMods) {
    for (const auto& m : mods) {
      wchar_t buf[8192];
      const DWORD n = GetPrivateProfileSectionW(L"Maps", buf, static_cast<DWORD>(std::size(buf)), (m + L"\\mod.ini").c_str());
      for (const wchar_t* p = buf; p < buf + n && *p; p += wcslen(p) + 1) {
        std::string line;
        for (const wchar_t* c = p; *c; ++c) line += (*c >= 0x20 && *c < 0x7F) ? static_cast<char>(*c) : '?';
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        const size_t eq = line.find('=');
        std::string tag = Lower(Trim(line.substr(0, eq)));
        std::string model = eq == std::string::npos ? std::string() : Trim(line.substr(eq + 1));
        if (tag.compare(0, 9, "fieldmap_") == 0) tag.erase(0, 9);
        if (model.empty()) model = tag;
        if (!tag.empty()) remap.emplace(tag, model);  // el primero gana: es el de más prioridad
      }
    }
  }

  std::vector<bool> missing(static_cast<size_t>(count), false);
  std::unordered_map<std::string, bool> cache;
  int none = 0;
  for (int id = 0; id < count; ++id) {
    std::string model = models[id];
    if (tags[id]) {
      const auto it = remap.find(Lower(Trim(tags[id] + 9)));
      if (it != remap.end()) model = it->second;
    }
    const std::string key = Lower(model);
    auto c = cache.find(key);
    if (c == cache.end()) {
      const std::string rel = "data\\" + plat + "\\field\\" + key + "\\" + key + ".elixir.gz";
      bool there = pak.count(rel) || FileExists(gameDir + Widen(rel));
      for (size_t i = 0; i < mods.size() && !there; ++i) there = FileExists(mods[i] + L"\\" + Widen(rel));
      c = cache.emplace(key, there).first;
    }
    missing[id] = !c->second;
    none += missing[id] ? 1 : 0;
  }
  log("MapSelector: %d de %d mapas sin archivo (%d PAK, %zu mod(s) activo(s)); salen con \"(no map)\"", none, count,
      paks, mods.size());
  return missing;
}

}  // namespace mapfiles
