// Barrel Mods: archivos sueltos que el juego lee como si vinieran de sus PAK.
//
// Cada mod es una carpeta barrel\mods\<mod>\ que copia las rutas del juego,
// p. ej. barrel\mods\Golf Lydie\Data\x64\Character\PC50D\... Los PACK*.PAK no
// se tocan ni se rearman: borrar la carpeta deja el juego como venía.
//
// Cómo abre archivos el juego (igual en Firis y en Lydie & Suelle):
//   1. Resuelve el nombre ("RES:Field/...") a una ruta completa, le quita la
//      carpeta del juego (ROOT:) y busca lo que queda ("Data\x64\Field\...")
//      en la tabla hash de cada PAK montado.
//   2. Si ningún PAK lo tiene, lo busca y lo abre del disco (FindFirstFileW,
//      CreateFileW) con la ruta completa. Así lee ya los videos y la música.
// Barrel Mods engancha los dos pasos: la búsqueda en el índice (MinHook,
// encontrada por patrón) dice "no está" cuando un mod activo trae el archivo,
// y las llamadas de disco del exe (su IAT) abren el del mod en su lugar.
#include "mods.h"

#include <windows.h>

#include <MinHook.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "aob.h"
#include "barrel.h"
#include "log.h"
#include "options.h"
#include "texts.h"

namespace barrel::mods {
namespace {

constexpr const char* kGroup = "Barrel Mods";
constexpr const wchar_t* kSection = L"BarrelMods";
constexpr const wchar_t* kListSection = L"BarrelMods.List";

// entry* Lookup(index, const char* ruta relativa a ROOT:): busca en la tabla
// hash del índice de un PAK; nullptr si no está (el juego cae al disco).
// Firis 0x67E9D0, Lydie & Suelle 0x7A6FE0 (una sola coincidencia en cada uno).
constexpr const char* kPakLookup =
    "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 20 48 8B FA 4C 8B F1 48 83 C8 FF 90 "
    "80 7C 02 01 00 48 8D 40 01 75 F5 44 8D 40 FF 41 8B C0 99 2B C2 D1 F8 48 63 C8 0F BE 04 39 49 63 C8 "
    "0F BE 14 39 0F BE 0F 03 C2 03 C1 48 8B CF 99 41 F7 7E 08";

struct Mod {
  std::wstring name;  // nombre de la carpeta
  std::string label;  // para el menú y el log (ASCII)
  size_t files = 0;
  size_t maps = 0;  // entradas de [Maps] en su mod.ini
  std::string version;
  size_t texts = 0;  // textos sueltos (Text_EN\*.txt, ver texts.cpp)
  std::atomic<bool> enabled{true};
  std::atomic<bool> claimed{false};  // lo maneja un plugin (SetModEnabled): sin interruptor propio
};

struct Provider {
  int mod;            // índice en g_mods
  std::wstring path;  // ruta completa del archivo dentro del mod
};

// Clave: ruta relativa a la carpeta del juego, en minúsculas y con '\'
// ("data\x64\field\..."). Cada lista va en orden de prioridad. No cambia
// después de Init, así que los hilos de carga la leen sin candado.
std::unordered_map<std::string, std::vector<Provider>> g_files;
std::vector<std::unique_ptr<Mod>> g_mods;  // en orden de prioridad
std::atomic<int> g_enabledCount{0};
std::wstring g_gameDir;         // con '\' final
std::string g_gameDirKey;       // igual, como clave (minúsculas, UTF-8)

std::mutex g_logMu;
std::unordered_set<std::string> g_loggedPak, g_loggedDisk;
std::atomic<int> g_samples{0};
bool g_trace = false;  // [BarrelMods] LogLookups: anota cada ruta que busca el juego
std::unordered_set<std::string> g_traced;

void Trace(const char* kind, const std::string& key, const char* extra) {
  if (!g_trace) return;
  {
    std::lock_guard<std::mutex> lk(g_logMu);
    if (!g_traced.insert(std::string(kind) + '|' + key + '|' + extra).second) return;
  }
  log::Write("Barrel Mods: [busca] %s %s%s", kind, key.c_str(), extra);
}

using PakLookup_t = void*(__fastcall*)(void* index, const char* rel);
PakLookup_t g_origLookup = nullptr;

using CreateFileW_t = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using FindFirstFileW_t = HANDLE(WINAPI*)(LPCWSTR, LPWIN32_FIND_DATAW);
using FindFirstFileExW_t = HANDLE(WINAPI*)(LPCWSTR, FINDEX_INFO_LEVELS, LPVOID, FINDEX_SEARCH_OPS, LPVOID, DWORD);
using GetFileAttributesW_t = DWORD(WINAPI*)(LPCWSTR);
using GetFileAttributesExW_t = BOOL(WINAPI*)(LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID);
CreateFileW_t g_createFileW = nullptr;
FindFirstFileW_t g_findFirstFileW = nullptr;
FindFirstFileExW_t g_findFirstFileExW = nullptr;
GetFileAttributesW_t g_getFileAttributesW = nullptr;
GetFileAttributesExW_t g_getFileAttributesExW = nullptr;

// --- rutas ---------------------------------------------------------------

std::string Utf8(const wchar_t* s, size_t n) {
  if (!n) return {};
  const int len = WideCharToMultiByte(CP_UTF8, 0, s, static_cast<int>(n), nullptr, 0, nullptr, nullptr);
  std::string r(static_cast<size_t>(len), '\0');
  WideCharToMultiByte(CP_UTF8, 0, s, static_cast<int>(n), r.data(), len, nullptr, nullptr);
  return r;
}

// '/' -> '\', minúsculas (solo ASCII: así coinciden la versión ancha y la
// angosta de la misma ruta) y sin separadores repetidos.
std::string Normalize(std::string s) {
  std::string r;
  r.reserve(s.size());
  for (char c : s) {
    if (c == '/') c = '\\';
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (c == '\\' && !r.empty() && r.back() == '\\') continue;
    r += c;
  }
  return r;
}

// La ruta que el juego busca en el índice de un PAK. Normalmente ya es
// relativa ("\Data\x64\..." o "Data/x64/..."); si viniera completa, se le
// quita la carpeta del juego.
std::string KeyFromPak(const char* rel) {
  std::string k = Normalize(rel);
  if (k.size() > 2 && k[1] == ':') {
    if (k.compare(0, g_gameDirKey.size(), g_gameDirKey) != 0) return {};
    k.erase(0, g_gameDirKey.size());
  }
  size_t i = 0;
  while (i < k.size() && (k[i] == '\\' || (k[i] == '.' && i + 1 < k.size() && k[i + 1] == '\\'))) ++i;
  return k.substr(i);
}

// Mod activo con más prioridad que trae `key`, o nullptr.
const Provider* Winner(const std::string& key) {
  const auto it = g_files.find(key);
  if (it == g_files.end()) return nullptr;
  for (const auto& p : it->second)
    if (g_mods[p.mod]->enabled.load(std::memory_order_relaxed)) return &p;
  return nullptr;
}

bool FirstTime(std::unordered_set<std::string>& set, const std::string& key) {
  std::lock_guard<std::mutex> lk(g_logMu);
  return set.insert(key).second;
}

// Ruta de disco del exe -> archivo del mod que la reemplaza.
const Provider* RedirectFor(LPCWSTR in, const char* api) {
  if (!in || g_enabledCount.load(std::memory_order_relaxed) <= 0) return nullptr;
  const bool wild = wcspbrk(in, L"*?") != nullptr;  // búsquedas con comodín: se dejan como están
  if (wild && !g_trace) return nullptr;
  wchar_t full[1024];
  const DWORD n = GetFullPathNameW(in, static_cast<DWORD>(std::size(full)), full, nullptr);
  if (!n || n >= std::size(full)) return nullptr;
  const wchar_t* f = full;
  if (wcsncmp(f, L"\\\\?\\", 4) == 0) f += 4;
  const size_t len = wcslen(f);
  if (len <= g_gameDir.size() || _wcsnicmp(f, g_gameDir.c_str(), g_gameDir.size()) != 0) return nullptr;
  const std::string key = Normalize(Utf8(f + g_gameDir.size(), len - g_gameDir.size()));
  Trace(api, key, "");
  return wild ? nullptr : Winner(key);
}

LPCWSTR Redirect(LPCWSTR in, const char* api) {
  const Provider* p = RedirectFor(in, api);
  if (!p) return in;
  const std::string key = Normalize(Utf8(p->path.c_str(), p->path.size()));
  if (FirstTime(g_loggedDisk, key))
    log::Write("Barrel Mods: %s sirve %ls (%s)", g_mods[p->mod]->label.c_str(), p->path.c_str(), api);
  return p->path.c_str();
}

// --- ganchos ---------------------------------------------------------------

void* __fastcall HookPakLookup(void* index, const char* rel) {
  void* entry = g_origLookup(index, rel);
  if (!rel) return entry;
  if (entry) texts::NoteFile(KeyFromPak(rel));  // aunque todos los mods estén apagados: se prenden en vivo
  if (g_enabledCount.load(std::memory_order_relaxed) <= 0) return entry;
  if (g_samples.load(std::memory_order_relaxed) < 3 && g_samples.fetch_add(1) < 3)
    log::Write("Barrel Mods: ejemplo de ruta buscada en un PAK: \"%s\"", rel);
  const std::string key = KeyFromPak(rel);
  if (key.empty()) return entry;
  // El juego pregunta PAK por PAK: "no" es de uno solo; si otro lo trae, sale
  // también la línea "(está en un PAK)".
  Trace("PAK", key, entry ? " (está en un PAK)" : " (no está en uno de los PAK)");
  const Provider* p = Winner(key);
  if (!p) return entry;
  if (entry && FirstTime(g_loggedPak, key))
    log::Write("Barrel Mods: %s reemplaza %s (estaba en un PAK)", g_mods[p->mod]->label.c_str(), key.c_str());
  return nullptr;  // "no está en el PAK": el juego lo abre del disco, y ahí se redirige
}

bool Writes(DWORD access) {
  return (access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA | DELETE)) != 0;
}

HANDLE WINAPI HookCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp,
                              DWORD flags, HANDLE tmpl) {
  // Nunca se escribe dentro de un mod: solo se redirige lo que se abre para leer.
  if (!Writes(access) && (disp == OPEN_EXISTING || disp == OPEN_ALWAYS)) name = Redirect(name, "CreateFileW");
  return g_createFileW(name, access, share, sa, disp, flags, tmpl);
}

HANDLE WINAPI HookFindFirstFileW(LPCWSTR name, LPWIN32_FIND_DATAW data) {
  return g_findFirstFileW(Redirect(name, "FindFirstFileW"), data);
}

HANDLE WINAPI HookFindFirstFileExW(LPCWSTR name, FINDEX_INFO_LEVELS level, LPVOID data, FINDEX_SEARCH_OPS op,
                                   LPVOID filter, DWORD flags) {
  return g_findFirstFileExW(Redirect(name, "FindFirstFileExW"), level, data, op, filter, flags);
}

DWORD WINAPI HookGetFileAttributesW(LPCWSTR name) {
  return g_getFileAttributesW(Redirect(name, "GetFileAttributesW"));
}

BOOL WINAPI HookGetFileAttributesExW(LPCWSTR name, GET_FILEEX_INFO_LEVELS level, LPVOID info) {
  return g_getFileAttributesExW(Redirect(name, "GetFileAttributesExW"), level, info);
}

// Cambia la ranura de la IAT del exe que apunta a kernel32!`fn`.
template <typename T>
bool PatchIat(const char* fn, T detour, T* real) {
  HMODULE exe = GetModuleHandleW(nullptr);
  auto base = reinterpret_cast<BYTE*>(exe);
  auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  void* targets[2] = {};
  if (HMODULE k = GetModuleHandleW(L"kernel32.dll")) targets[0] = reinterpret_cast<void*>(GetProcAddress(k, fn));
  if (HMODULE k = GetModuleHandleW(L"kernelbase.dll")) targets[1] = reinterpret_cast<void*>(GetProcAddress(k, fn));
  if (!dir.VirtualAddress) return false;
  for (auto d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
    for (auto t = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk); t->u1.Function; ++t) {
      void* cur = reinterpret_cast<void*>(t->u1.Function);
      if (!cur || (cur != targets[0] && cur != targets[1])) continue;
      auto slot = reinterpret_cast<void**>(&t->u1.Function);
      DWORD old;
      if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
      *real = reinterpret_cast<T>(*slot);
      *slot = reinterpret_cast<void*>(detour);
      VirtualProtect(slot, sizeof(void*), old, &old);
      return true;
    }
  }
  return false;
}

// --- carpetas --------------------------------------------------------------

std::string Ascii(const std::wstring& s) {
  std::string r;
  for (wchar_t c : s) r += (c >= 0x20 && c < 0x7F) ? static_cast<char>(c) : '?';
  return r;
}

std::vector<std::wstring> SubDirs(const std::wstring& dir) {
  std::vector<std::wstring> r;
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
  if (h == INVALID_HANDLE_VALUE) return r;
  do {
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
    if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    r.emplace_back(fd.cFileName);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  return r;
}

// Archivos de `dir` (recursivo), con su ruta relativa a la carpeta del mod.
void Scan(const std::wstring& dir, const std::wstring& rel, std::vector<std::wstring>* out) {
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    const std::wstring r = rel.empty() ? fd.cFileName : rel + L"\\" + fd.cFileName;
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
      Scan(dir + L"\\" + fd.cFileName, r, out);
    else
      out->push_back(r);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
}

std::vector<std::wstring> SplitList(const wchar_t* s) {
  std::vector<std::wstring> r;
  std::wstring cur;
  for (const wchar_t* p = s;; ++p) {
    if (!*p || *p == L',') {
      const size_t a = cur.find_first_not_of(L" \t"), b = cur.find_last_not_of(L" \t");
      if (a != std::wstring::npos) r.push_back(cur.substr(a, b - a + 1));
      cur.clear();
      if (!*p) break;
    } else {
      cur += *p;
    }
  }
  return r;
}

void Recount() {
  int n = 0;
  for (const auto& m : g_mods) n += m->enabled.load() ? 1 : 0;
  g_enabledCount.store(n);
}

void OnToggle(int32_t value, void* user) {
  Mod* m = static_cast<Mod*>(user);
  m->enabled.store(value != 0);
  Recount();
  log::Write("Barrel Mods: %s %s (cuenta la próxima vez que el juego cargue cada archivo%s)", m->label.c_str(),
             value ? "activado" : "desactivado", m->texts ? "; los textos, desde ya" : "");
}

// --- mapas: [Maps] del mod.ini ---------------------------------------------
// Los archivos de un campo solo se piden si la tabla de mapas del juego (en
// memoria) dice qué modelo usa: Field\<modelo>\<modelo>.elixir.gz y
// Saves\field\<modelo>.xml. En Lydie & Suelle hay mapas que vienen en la lista
// (FIELDMAP_S07_M_FOREST_01, el bosque de Firis) pero con un modelo de relleno
// (S01_I_ATELIER_01). Con
//   [Maps]
//   S07_M_FOREST_01=S07_M_FOREST_01
// el mapa usa ese modelo, y sus archivos salen del mod.

// GetFieldMapTag(id): `cmp edx, N; ja; movsxd rax,edx; lea rcx,[tabla]; mov rax,[rcx+rax*8]; ret`.
// Igual en los dos juegos (Firis N=337, Lydie N=340).
constexpr char kTagGetter[] = "81 FA ?? ?? 00 00 77 0F 48 63 C2 48 8D 0D ?? ?? ?? ?? 48 8B 04 C1 C3 33 C0 C3";
// `mov r10,[tabla de mapas]`: Firis (FMStateFastTravel) vector en +0x10,
// entradas de 0x60; Lydie vector en +0x28, entradas de 0x50. La entrada
// empieza con el nombre del modelo (const char*).
constexpr char kFirisMapTable[] =
    "4C 8B 15 ?? ?? ?? ?? 45 33 C0 44 89 4C 24 ?? C7 44 24 ?? 00 00 00 00 45 85 C9 78 ?? 49 8B 4A 18 48 B8 AB AA AA "
    "AA AA AA AA 2A 49 2B 4A 10";
constexpr char kLydieMapTable[] =
    "4C 8B 15 ?? ?? ?? ?? 0F 57 C0 F3 0F 11 44 24 ?? 44 89 4C 24 ?? 45 85 C9 78 ?? 49 8B 4A 30 48 B8 67 66 66 66 66 "
    "66 66 66 49 2B 4A 28";

struct MapEdit {
  int mod;
  int id;             // FIELDMAP_* = índice en la tabla
  std::string tag;    // sin "FIELDMAP_"
  std::string model;  // nombre de la carpeta en Data\x64\Field
  // [Arrivals] (solo Firis): dónde queda Firis al viajar a este mapa.
  bool hasArrival = false;
  float arrival[3] = {};  // metros, como la tabla del juego
  float yaw = 0.0f;       // grados; 0 = hacia +Z
};
std::vector<std::unique_ptr<MapEdit>> g_mapEdits;  // en orden de prioridad
const char* const* g_mapTags = nullptr;
int g_mapTagCount = 0;
uint8_t** g_mapTable = nullptr;
size_t g_mapVecOff = 0, g_mapEntrySize = 0;
uintptr_t g_exeBegin = 0, g_exeEnd = 0;

// Punto de llegada en la entrada de Firis (x, y, z en metros). Lo leen el
// viaje rápido y MapSelector.
constexpr size_t kFirisEntrySize = 0x60;
constexpr size_t kFirisArrival = 0x2C;

// Pone al jugador en el mapa recién cargado (Firis 0x241880). La tabla no
// tiene ángulo: quien viaja por ella deja el giro de la petición en 0, y aquí
// se pone el del mod. La cámara se acomoda sola detrás, con ese mismo giro.
constexpr char kFirisPlacePlayer[] =
    "40 56 48 83 EC 50 48 89 5C 24 60 48 8B F1 48 89 7C 24 68 48 8B DA 49 8B F8 E8 ?? ?? ?? ?? 8B D0 48 8B CB E8 ?? "
    "?? ?? ?? F3 0F 10 47 08 48 8D 54 24 30 F3 0F 10 4F 0C";
struct FirisTravel {
  int32_t map;
  float yaw;  // grados
  float x, y, z;  // aquí ya en cm
};
using PlacePlayer_t = void*(__fastcall*)(void* mgr, void* charas, FirisTravel* to);
PlacePlayer_t g_origPlacePlayer = nullptr;

bool FindMapTables() {
  if (g_mapTags) return true;
  auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(exe + reinterpret_cast<IMAGE_DOS_HEADER*>(exe)->e_lfanew);
  g_exeBegin = reinterpret_cast<uintptr_t>(exe);
  g_exeEnd = g_exeBegin + nt->OptionalHeader.SizeOfImage;

  uint8_t* fn = aob::FindUnique(kTagGetter);
  if (!fn) {
    log::Write("Barrel Mods: no encontré la lista de mapas (FIELDMAP_*); se ignoran los [Maps] de los mod.ini");
    return false;
  }
  auto* tags = reinterpret_cast<const char* const*>(aob::Rel32(fn + 14));
  int32_t maxId;
  std::memcpy(&maxId, fn + 2, 4);
  if (maxId < 10 || maxId > 4000 || !tags[0] || strncmp(tags[0], "FIELDMAP_", 9) != 0) {
    log::Write("Barrel Mods: la lista de mapas en exe+0x%llX no es FIELDMAP_*; se ignoran los [Maps]",
               static_cast<unsigned long long>(fn - exe));
    return false;
  }
  if (uint8_t* t = aob::FindUnique(kFirisMapTable)) {
    g_mapTable = reinterpret_cast<uint8_t**>(aob::Rel32(t + 3));
    g_mapVecOff = 0x10;
    g_mapEntrySize = 0x60;
  } else if (uint8_t* t2 = aob::FindUnique(kLydieMapTable)) {
    g_mapTable = reinterpret_cast<uint8_t**>(aob::Rel32(t2 + 3));
    g_mapVecOff = 0x28;
    g_mapEntrySize = 0x50;
  } else {
    log::Write("Barrel Mods: no encontré la tabla de mapas del juego; se ignoran los [Maps]");
    return false;
  }
  g_mapTags = tags;
  g_mapTagCount = maxId + 1;
  log::Write("Barrel Mods: %d mapas (FIELDMAP_*); tabla de mapas en exe+0x%llX", g_mapTagCount,
             static_cast<unsigned long long>(reinterpret_cast<uint8_t*>(g_mapTable) - exe));
  return true;
}

int MapId(const std::string& tag) {
  for (int id = 0; id < g_mapTagCount; ++id)
    if (g_mapTags[id] && _stricmp(g_mapTags[id] + 9, tag.c_str()) == 0) return id;
  return -1;
}

// [Maps] del mod.ini del mod `idx`.
void ReadMaps(int idx, const std::wstring& modIni) {
  wchar_t buf[8192];
  const DWORD n = GetPrivateProfileSectionW(L"Maps", buf, static_cast<DWORD>(std::size(buf)), modIni.c_str());
  Mod* m = g_mods[idx].get();
  for (const wchar_t* p = buf; p < buf + n && *p; p += wcslen(p) + 1) {
    std::string line = Ascii(p);
    if (line.empty() || line[0] == ';' || line[0] == '#') continue;
    const size_t eq = line.find('=');
    auto trim = [](std::string s) {
      const size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
      return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    std::string tag = trim(line.substr(0, eq));
    std::string model = eq == std::string::npos ? std::string() : trim(line.substr(eq + 1));
    if (_strnicmp(tag.c_str(), "FIELDMAP_", 9) == 0) tag.erase(0, 9);
    if (model.empty()) model = tag;
    for (char& c : tag) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    if (tag.empty()) continue;
    if (!FindMapTables()) return;
    const int id = MapId(tag);
    if (id < 0) {
      log::Write("Barrel Mods:    [Maps] %s: este juego no tiene FIELDMAP_%s; se ignora", tag.c_str(), tag.c_str());
      continue;
    }
    std::string key = "data\\x64\\field\\" + Normalize(model) + "\\" + Normalize(model) + ".elixir.gz";
    log::Write("Barrel Mods:    [Maps] %s (id %d) usa el modelo %s%s", tag.c_str(), id, model.c_str(),
               g_files.count(key) ? "" : " (ningún mod trae su .elixir.gz; tiene que estar en los PAK)");
    g_mapEdits.push_back(std::make_unique<MapEdit>(MapEdit{idx, id, tag, model}));
    ++m->maps;
  }
}

// [Arrivals] del mod.ini: `mapa = x, y, z[, grados]`, para un mapa que el
// mismo mod tiene en [Maps].
void ReadArrivals(int idx, const std::wstring& modIni) {
  for (const auto& e : g_mapEdits) {
    if (e->mod != idx) continue;
    wchar_t buf[128];
    const std::wstring tag(e->tag.begin(), e->tag.end());
    if (!GetPrivateProfileStringW(L"Arrivals", tag.c_str(), L"", buf, static_cast<DWORD>(std::size(buf)),
                                  modIni.c_str()))
      continue;
    float v[4] = {};
    const int n = swscanf_s(buf, L"%f , %f , %f , %f", &v[0], &v[1], &v[2], &v[3]);
    const bool sane = n >= 3 && std::all_of(v, v + 4, [](float f) { return std::isfinite(f) && std::fabs(f) < 1e5f; });
    if (!sane || g_mapEntrySize != kFirisEntrySize) {
      log::Write("Barrel Mods:    [Arrivals] %s: %s; se ignora", e->tag.c_str(),
                 sane ? "por ahora solo funciona en Firis" : "se espera x, y, z, grados");
      continue;
    }
    std::copy(v, v + 3, e->arrival);
    e->yaw = v[3];
    e->hasArrival = true;
    log::Write("Barrel Mods:    [Arrivals] %s: (%.2f, %.2f, %.2f) m, %.1f grados", e->tag.c_str(), v[0], v[1], v[2],
               v[3]);
  }
}

// El cambio de más prioridad activo para ese mapa, o nullptr.
const MapEdit* ActiveEdit(int id) {
  for (const auto& o : g_mapEdits)
    if (o->id == id && g_mods[o->mod]->enabled.load(std::memory_order_relaxed)) return o.get();
  return nullptr;
}

void* __fastcall HookPlacePlayer(void* mgr, void* charas, FirisTravel* to) {
  const MapEdit* e = to ? ActiveEdit(to->map) : nullptr;
  // Solo si llega justo al punto del mod: una partida guardada o una puerta
  // traen su propio lugar y su propio giro.
  if (e && e->hasArrival && std::fabs(to->x - e->arrival[0] * 100.0f) < 1.0f &&
      std::fabs(to->y - e->arrival[1] * 100.0f) < 1.0f && std::fabs(to->z - e->arrival[2] * 100.0f) < 1.0f) {
    to->yaw = e->yaw;
    log::Write("Barrel Mods: llegada a %s con el giro del mod (%.1f grados)", e->tag.c_str(), e->yaw);
  }
  return g_origPlacePlayer(mgr, charas, to);
}

void InstallArrivalHook() {
  if (std::none_of(g_mapEdits.begin(), g_mapEdits.end(), [](const auto& e) { return e->hasArrival; })) return;
  uint8_t* p = aob::FindUnique(kFirisPlacePlayer);
  if (!p) {
    log::Write("Barrel Mods: no encontré la función de llegada; [Arrivals] cambia el lugar pero no el giro");
    return;
  }
  MH_STATUS s =
      MH_CreateHook(p, reinterpret_cast<void*>(&HookPlacePlayer), reinterpret_cast<void**>(&g_origPlacePlayer));
  if (s == MH_OK) s = MH_EnableHook(p);
  log::Write("Barrel Mods: función de llegada en exe+0x%llX (%s)",
             static_cast<unsigned long long>(p - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))),
             MH_StatusToString(s));
}

// Hilo: pone el modelo de cada mapa en la tabla del juego (que se arma
// después de que carga el loader) y lo regresa si se apaga el mod. Cuenta la
// próxima vez que se entre al mapa.
DWORD WINAPI MapWatcher(void*) {
  std::unordered_map<int, const char*> original;  // id -> nombre de la tabla del juego
  std::unordered_map<int, const char*> logged;
  std::unordered_map<int, std::array<float, 3>> originalArrival;
  for (;;) {
    Sleep(250);
    uint8_t* table = *g_mapTable;
    if (!table) continue;
    uint8_t* begin = *reinterpret_cast<uint8_t**>(table + g_mapVecOff);
    uint8_t* end = *reinterpret_cast<uint8_t**>(table + g_mapVecOff + 8);
    if (!begin || end <= begin) continue;
    const size_t count = static_cast<size_t>(end - begin) / g_mapEntrySize;
    for (const auto& e : g_mapEdits) {
      if (static_cast<size_t>(e->id) >= count) continue;
      auto** slot = reinterpret_cast<const char**>(begin + static_cast<size_t>(e->id) * g_mapEntrySize);
      const char* cur = *slot;
      bool ours = false;
      for (const auto& o : g_mapEdits) ours = ours || cur == o->model.c_str();
      if (!ours && !original.count(e->id)) {
        // Se revisa que sea un nombre dentro del exe antes de tocar nada.
        const auto c = reinterpret_cast<uintptr_t>(cur);
        if (c && (c < g_exeBegin || c >= g_exeEnd)) {
          if (!logged.count(-1 - e->id)) {
            log::Write("Barrel Mods: la entrada del mapa %s no tiene la forma esperada; no se toca", e->tag.c_str());
            logged[-1 - e->id] = nullptr;
          }
          continue;
        }
        original[e->id] = cur;
      }
      // El de más prioridad activo para este mapa, o el original.
      const MapEdit* win = ActiveEdit(e->id);
      if (g_mapEntrySize == kFirisEntrySize) {
        auto* arrival = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(slot) + kFirisArrival);
        const bool moved = win && win->hasArrival;
        if (moved && !originalArrival.count(e->id))
          originalArrival[e->id] = {arrival[0], arrival[1], arrival[2]};
        if (moved || originalArrival.count(e->id)) {
          const float* to = moved ? win->arrival : originalArrival[e->id].data();
          if (!std::equal(to, to + 3, arrival)) std::copy(to, to + 3, arrival);
        }
      }
      const char* want = win ? win->model.c_str() : original[e->id];
      if (cur == want) continue;
      *slot = want;
      if (logged[e->id] != want) {
        logged[e->id] = want;
        log::Write("Barrel Mods: mapa %s -> modelo %s (%s)", e->tag.c_str(), want ? want : "(ninguno)",
                   win ? g_mods[win->mod]->label.c_str() : "el del juego");
      }
    }
  }
}

void InstallHooks() {
  size_t n = 0;
  if (uint8_t* p = aob::FindUnique(kPakLookup, &n)) {
    MH_STATUS s = MH_CreateHook(p, reinterpret_cast<void*>(&HookPakLookup), reinterpret_cast<void**>(&g_origLookup));
    if (s == MH_OK) s = MH_EnableHook(p);
    if (s == MH_OK)
      log::Write("Barrel Mods: búsqueda en el índice de los PAK enganchada en exe+0x%llX",
                 static_cast<unsigned long long>(p - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
    else
      log::Write("Barrel Mods: ERROR al enganchar la búsqueda en los PAK (%s)", MH_StatusToString(s));
  } else {
    log::Write("Barrel Mods: no encontré la búsqueda en el índice de los PAK (%zu coincidencias); solo se "
               "sirven archivos que el juego no tiene en sus PAK", n);
  }

  int ok = 0;
  ok += PatchIat("CreateFileW", &HookCreateFileW, &g_createFileW);
  ok += PatchIat("FindFirstFileW", &HookFindFirstFileW, &g_findFirstFileW);
  ok += PatchIat("FindFirstFileExW", &HookFindFirstFileExW, &g_findFirstFileExW);
  ok += PatchIat("GetFileAttributesW", &HookGetFileAttributesW, &g_getFileAttributesW);
  ok += PatchIat("GetFileAttributesExW", &HookGetFileAttributesExW, &g_getFileAttributesExW);
  log::Write("Barrel Mods: %d llamada(s) de disco del exe redirigidas (CreateFileW%s%s%s%s)", ok,
             g_findFirstFileW ? ", FindFirstFileW" : "", g_findFirstFileExW ? ", FindFirstFileExW" : "",
             g_getFileAttributesW ? ", GetFileAttributesW" : "", g_getFileAttributesExW ? ", GetFileAttributesExW" : "");
  if (!g_createFileW) log::Write("Barrel Mods: ERROR, el exe no importa CreateFileW; los mods no se van a leer");
}

}  // namespace

void Init(const std::wstring& gameDir, const std::wstring& iniPath) {
  const wchar_t* ini = iniPath.c_str();
  g_gameDir = gameDir;
  if (!g_gameDir.empty() && g_gameDir.back() != L'\\') g_gameDir += L'\\';
  g_gameDirKey = Normalize(Utf8(g_gameDir.c_str(), g_gameDir.size()));

  const std::wstring root = g_gameDir + L"barrel\\mods";
  if (GetFileAttributesW((g_gameDir + L"barrel\\scripts").c_str()) != INVALID_FILE_ATTRIBUTES)
    log::Write("Barrel Scripts: barrel\\scripts existe, pero los scripts todavía no están hechos; se ignora");
  g_trace = GetPrivateProfileIntW(kSection, L"LogLookups", 0, ini) != 0;
  if (g_trace) log::Write("Barrel Mods: LogLookups=1, se anota cada ruta que busca el juego (una vez cada una)");
  if (!GetPrivateProfileIntW(kSection, L"Enabled", 1, ini)) {
    log::Write("Barrel Mods: desactivados en el ini ([%ls] Enabled=0)", kSection);
    return;
  }
  std::vector<std::wstring> names = SubDirs(root);
  if (names.empty()) {
    log::Write("Barrel Mods: ninguno (%ls no existe o está vacía)", root.c_str());
    return;
  }

  // Prioridad: los de [BarrelMods] Order primero, en ese orden; luego el
  // resto en orden alfabético.
  std::sort(names.begin(), names.end(),
            [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
  wchar_t order[2048] = {};
  GetPrivateProfileStringW(kSection, L"Order", L"", order, static_cast<DWORD>(std::size(order)), ini);
  size_t front = 0;
  for (const auto& want : SplitList(order)) {
    for (size_t i = front; i < names.size(); ++i) {
      if (_wcsicmp(names[i].c_str(), want.c_str()) == 0) {
        std::rotate(names.begin() + front, names.begin() + i, names.begin() + i + 1);
        ++front;
        break;
      }
    }
  }

  size_t total = 0;
  for (const auto& name : names) {
    auto m = std::make_unique<Mod>();
    m->name = name;
    m->label = Ascii(name);
    wchar_t version[24] = L"";
    GetPrivateProfileStringW(L"Mod", L"Version", L"", version, static_cast<DWORD>(std::size(version)),
                             (root + L"\\" + name + L"\\mod.ini").c_str());
    m->version = Ascii(version);
    m->enabled.store(GetPrivateProfileIntW(kListSection, name.c_str(), 1, ini) != 0);
    const int idx = static_cast<int>(g_mods.size());
    const std::wstring dir = root + L"\\" + name;
    std::vector<std::wstring> files;
    Scan(dir, L"", &files);
    size_t outside = 0;
    for (const auto& rel : files) {
      std::string key = Normalize(Utf8(rel.c_str(), rel.size()));
      // Los PAK traen Data\, Saves\, Event\, Script\, DLC\...: vale cualquier
      // subcarpeta. Lo suelto en la raíz del mod (un readme, una imagen) y
      // barrel\ no se sirven.
      if (key.find('\\') == std::string::npos || key.compare(0, 7, "barrel\\") == 0) {
        if (key != "mod.ini") ++outside;
        continue;
      }
      std::string lang;
      if (texts::IsTextFile(key, &lang)) {
        m->texts += texts::Load(dir + L"\\" + rel, lang, m->label, &m->enabled);
        continue;
      }
      g_files[key].push_back({idx, dir + L"\\" + rel});
      ++m->files;
    }
    total += m->files;
    log::Write("Barrel Mods: %d. %s %s: %zu archivo(s)%s", idx + 1, m->label.c_str(),
               m->version.empty() ? "sin versión" : ("v" + m->version).c_str(), m->files,
               m->enabled.load() ? "" : " (desactivado en el ini)");
    if (m->texts) log::Write("Barrel Mods:    %zu texto(s) suelto(s)", m->texts);
    if (outside) log::Write("Barrel Mods:    %zu archivo(s) en la raíz del mod o en barrel\\ (se ignoran)", outside);
    g_mods.push_back(std::move(m));
  }

  // mod.ini de cada mod (ya con los archivos de todos escaneados).
  for (size_t i = 0; i < g_mods.size(); ++i) {
    const std::wstring modIni = root + L"\\" + g_mods[i]->name + L"\\mod.ini";
    if (GetFileAttributesW(modIni.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
    log::Write("Barrel Mods: %s: mod.ini", g_mods[i]->label.c_str());
    ReadMaps(static_cast<int>(i), modIni);
    ReadArrivals(static_cast<int>(i), modIni);
  }

  // Conflictos: mismo archivo en dos mods. Gana el de más prioridad que esté
  // activo; si se apaga, entra el siguiente.
  std::vector<std::pair<std::string, const std::vector<Provider>*>> conflicts;
  for (const auto& [key, list] : g_files)
    if (list.size() > 1) conflicts.emplace_back(key, &list);
  std::sort(conflicts.begin(), conflicts.end());
  size_t shown = 0;
  for (const auto& [key, list] : conflicts) {
    if (shown++ >= 20) continue;
    std::string others;
    for (size_t i = 1; i < list->size(); ++i) others += (i > 1 ? ", " : "") + g_mods[(*list)[i].mod]->label;
    log::Write("Barrel Mods: conflicto: %s está en %s y en %s; gana %s", key.c_str(),
               g_mods[(*list)[0].mod]->label.c_str(), others.c_str(), g_mods[(*list)[0].mod]->label.c_str());
  }
  if (shown > 20) log::Write("Barrel Mods: ... y %zu conflicto(s) más", shown - 20);
  Recount();
  log::Write("Barrel Mods: %zu mod(s), %zu archivo(s), %zu conflicto(s), %d activo(s)", g_mods.size(), total,
             conflicts.size(), g_enabledCount.load());

  const bool logTexts = GetPrivateProfileIntW(kSection, L"LogTexts", 0, ini) != 0;
  if (total || texts::Any() || logTexts) InstallHooks();
  if (texts::Any() || logTexts) texts::Install(logTexts);
  InstallArrivalHook();
  if (!g_mapEdits.empty()) {
    if (HANDLE t = CreateThread(nullptr, 0, &MapWatcher, nullptr, 0, nullptr)) CloseHandle(t);
  }
}

bool SetEnabled(const char* mod, bool enabled) {
  if (!mod) return false;
  for (const auto& m : g_mods) {
    if (_stricmp(m->label.c_str(), mod) != 0) continue;
    const bool first = !m->claimed.exchange(true);
    if (first || m->enabled.load() != enabled) {
      m->enabled.store(enabled);
      Recount();
      log::Write("Barrel Mods: %s %s por un plugin%s", m->label.c_str(), enabled ? "activado" : "desactivado",
                 first ? " (ya no sale aparte en el menú)" : "");
    }
    return true;
  }
  log::Write("Barrel Mods: un plugin pidió \"%s\", pero no hay un mod con ese nombre", mod);
  return false;
}

std::string Version(const std::string& mod) {
  for (const auto& m : g_mods)
    if (_stricmp(m->label.c_str(), mod.c_str()) == 0) return m->version;
  return {};
}

void AddSwitches() {
  if (g_mods.empty()) return;
  for (size_t i = 0; i < g_mods.size(); ++i) {
    Mod* m = g_mods[i].get();
    if (m->claimed.load()) continue;
    char help[160];
    char maps[48] = "";
    if (m->maps) snprintf(maps, sizeof maps, ", %zu map%s", m->maps, m->maps == 1 ? "" : "s");
    char texts[48] = "";
    if (m->texts) snprintf(texts, sizeof texts, ", %zu text%s", m->texts, m->texts == 1 ? "" : "s");
    snprintf(help, sizeof help, "%zu file%s%s%s. Priority %zu of %zu.", m->files, m->files == 1 ? "" : "s", maps,
             texts, i + 1, g_mods.size());
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = kGroup;
    o.label = m->label.c_str();
    o.help = help;
    o.section = kListSection;
    o.key = m->name.c_str();
    o.value = m->enabled.load() ? 1 : 0;
    o.onChange = &OnToggle;
    o.user = m;
    options::Add(&o);
  }
  options::SetDescription(kGroup,
                          "Loose files in barrel\\mods\\<mod>\\ that the game uses instead of its own. "
                          "Changes apply the next time the game loads each file.");
}

}  // namespace barrel::mods
