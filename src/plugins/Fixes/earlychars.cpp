// Los personajes de cada zona, mientras se carga el mapa (Atelier Lydie & Suelle DX).
//
// Al cambiar de zona el juego pide el mapa y lo espera; luego sus objetos, y los
// espera; y al final, por cada monstruo, planta y persona, pide su modelo, sus
// texturas y sus movimientos, casi todos de uno en uno: lo pide, lo espera y sigue
// con el otro. Todo va en la misma fila (la 1, un solo hilo). En una medición,
// entrar a S55 fueron 150 ms de mapa y objetos y después 190 de unos
// cien archivos de personajes.
//
// El plugin apunta qué personajes pidió cada zona (GalleryFixes-personajes.txt, en
// la carpeta del juego). La siguiente vez, en cuanto el juego pide el mapa de esa
// zona, el plugin pide lo mismo en la fila 0, que casi no se usa: el mapa se carga
// en su fila de siempre y los personajes en la otra, al mismo tiempo. Cuando el
// juego los pide, su propia tabla (busca por nombre) le da el que ya está o el que
// viene en camino. La primera visita a una zona es como en el juego: no hay lista.
// Si la zona pide otros (otra hora, otra parte de la historia), la lista se cambia.
//
// Pedir en otra fila: cada archivo apunta su fila (+0x10) y quien lo espera la
// busca ahí. Dos filas armando texturas a la vez ya lo hace el juego (la 2 las pide
// con la misma función). Modelos en dos filas a la vez no lo hace por su cuenta;
// en Atelier Sophie lo hace nopopin.cpp desde el 2026-12-24 con el mismo motor.
//
// En cada fila caben 63 pedidos y una zona puede pedir más de cien archivos: se van
// metiendo conforme hay lugar, cada vez que el hilo principal revisa si ya llegó lo
// que espera (RowEmpty).
//
// Cada archivo pedido así lleva una referencia del plugin, igual que cuando dos
// personajes usan el mismo modelo. Se suelta cuando la zona ya no pide más; nunca
// antes de que el archivo termine de cargar (llegaría a cero en la fila).
//
// Si el juego ya se está cerrando no se pide nada: el hilo de la fila ya terminó y el
// juego se quedaría esperando esos archivos (END GAME en el título, ver quitwait.cpp).
//
// Direcciones del exe de antes: Request 0x6F6FA0, Release 0x6F4890, RowEmpty
// 0x6F9290, las filas 0x110BBC0, pedir .elixir 0x707B20, texturas 0x707490, modelos 0x714B70 con los datos de 0x757330.
#include "earlychars.h"

#include <windows.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "aob.h"
#include "quitwait.h"

namespace earlychars {
namespace {

// void* Request(nombre, fila, alLlegar, datos, tamaño, banderas)
constexpr const char* kRequest =
    "48 8B C4 4C 89 48 20 4C 89 40 18 89 50 10 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 48 FE FF FF 48 81 EC 80 02 00 "
    "00 48 C7 85 80 00 00 00 FE FF FF FF 48 89 58 08 48 8B D9 48 8B 15 ?? ?? ?? ?? 48 8D 4D 88 E8 ?? ?? ?? ??";
constexpr size_t kRequestLock = 0x3C;
// int Release(archivo): suelta una referencia; en cero lo destruye.
constexpr const char* kRelease =
    "48 89 5C 24 10 48 89 6C 24 18 56 48 83 EC 20 48 8B 35 ?? ?? ?? ?? 48 8B D9 48 8D 4E 10 FF 15 ?? ?? ?? ?? 83 03 "
    "FF 8B 2B 75";
constexpr size_t kReleaseLock = 0x12;
// bool RowEmpty(fila): la llama cada vuelta de la espera de un archivo; de paso le avisa al hilo de la fila.
constexpr const char* kRowEmpty =
    "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 40 48 63 C1 48 8D 1C 40 48 C1 E3 04 48 8D 05 ?? ?? ?? ?? "
    "48 03 D8 48 8B 53 08 48 8B 52 08 48 8D 4C 24 48 E8";
constexpr size_t kRowsAt = 0x22, kRowSize = 0x30, kRowRoom = 0x18, kRowPending = 0x20;
// Las funciones cortas con que el juego pide: (nombre, fila, número). Puede haber
// varias iguales; se distinguen por la función que arma el archivo (el lea r8).
constexpr const char* kAskElixir =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 40 8B F2 48 8B E9 48 8B 0D ?? ?? ?? ?? 33 DB 33 D2 48 89 "
    "5C 24 30 89 5C 24 38 41 8B F8 E8 ?? ?? ?? ?? 4C 8B C8 48 85 C0 74 0F 48 8B 40 08 49 8D 59 08 48 63 48 04 48 03 D9 "
    "C6 44 24 28 00 4C 8D 4C 24 30 4C 8D 05 ?? ?? ?? ?? 48 C7 44 24 20 10 00 00 00 8B D6 48 89 5C 24 30 48 8B CD 89 7C "
    "24 38 E8";
constexpr const char* kAskTexture =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 41 8B D8 48 C7 44 24 58 00 00 0C 00 8B FA 48 8B F1 E8 ?? ?? ?? ?? 4C "
    "8D 4C 24 58 C6 44 24 28 00 4C 8D 05 ?? ?? ?? ?? 66 C7 44 24 58 00 00 8B D7 C6 44 24 5A 0C 48 8B CE 89 5C 24 5C 48 "
    "C7 44 24 20 08 00 00 00 E8";
// El modelo: (nombre, fila, datos); los datos los arma Make(datos, a, b).
constexpr const char* kAskModel =
    "48 83 EC 38 4D 8B C8 C6 44 24 28 00 4C 8D 05 ?? ?? ?? ?? 48 C7 44 24 20 20 00 00 00 E8";
constexpr const char* kMakeModel =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 41 8B F8 8B F2 48 8B D9 E8 ?? ?? ?? ?? C6 03 00 33 D2 48 8B 0D ?? ?? "
    "?? ?? E8 ?? ?? ?? ?? 4C 8B C8 48 85 C0 74 0F 48 8B 40 08 48 63 48 04 49 8D 41 08 48 03 C1 48 89 43 08 0F B6 05 ?? "
    "?? ?? ?? 88 43 10 48 8B C3 89 73 14 48 8B 74 24 38 C6 43 11 0C 89 7B 18";
struct Shape {
  const char* pattern;
  size_t onLoad, call, value;  // el lea r8, la llamada a Request y dónde va el número en los datos
};
constexpr Shape kShapes[] = {{kAskElixir, 0x59, 0x74, 8}, {kAskTexture, 0x32, 0x54, 4}};
constexpr size_t kModelOnLoad = 0x0F, kModelCall = 0x1C, kModelData = 0x20, kModelA = 0x14, kModelB = 0x18;

constexpr size_t kFileState = 4;
constexpr int kDone = 4, kFailed = 5;
constexpr int kRow = 0;                         // la fila que el juego casi no usa
constexpr int kLeaveRoom = 9;                   // lugares que se le dejan al juego en ella
constexpr double kQuietMs = 1000;               // sin pedir nada en este rato, la zona ya terminó de cargar
constexpr double kLongestMs = 15000;            // y nunca cuenta más que esto
constexpr size_t kMaxFiles = 400, kMaxAreas = 1024, kMaxName = 128;
constexpr const wchar_t* kListFile = L"GalleryFixes-personajes.txt";

using RequestFn = void* (*)(const char* name, int row, void* onLoad, void* data, size_t size, int flags);
using RowEmptyFn = bool (*)(int row);
using ReleaseFn = int (*)(uint8_t* file);
using AskFn = void* (*)(const char* name, int row, int value);
using AskModelFn = void* (*)(const char* name, int row, void* data);
using MakeFn = void* (*)(void* data, int a, int b);

uint8_t* g_request = nullptr;
RequestFn g_origRequest = nullptr;
ReleaseFn g_release = nullptr;
uint8_t *g_rowEmpty = nullptr, *g_row = nullptr;
RowEmptyFn g_origRowEmpty = nullptr;
struct Kind {
  const void* onLoad;
  AskFn ask;     // nullptr = es el modelo
  size_t value;
};
constexpr int kMaxKinds = 8;
Kind g_kinds[kMaxKinds];
int g_kindCount = 0;
AskModelFn g_askModel = nullptr;
MakeFn g_makeModel = nullptr;

LogFn g_log = nullptr;
std::atomic<bool> g_on{false};
std::atomic<DWORD> g_thread{0};  // el hilo que pide los mapas: lo de abajo solo lo toca él

struct Ask {
  const void* onLoad;
  int a, b;  // b: solo el modelo
  std::string name;
  bool operator==(const Ask& o) const { return onLoad == o.onLoad && a == o.a && b == o.b && name == o.name; }
};
struct Area {
  std::string name;
  std::vector<Ask> asks;
};
std::vector<Area> g_areas;
struct Held {
  uint8_t* file;
  bool used;  // el juego ya lo pidió
};
std::vector<Held> g_held;       // lo pedido de antemano para la zona que se está cargando
std::vector<uint8_t*> g_drop;   // lo que falta soltar
bool g_asking = false;          // es el plugin quien está pidiendo
struct Loading {
  bool open = false;
  std::string area;
  std::vector<Ask> asks;
  double start = 0, last = 0, lastPerson = 0;
  int asked = 0, ready = 0, coming = 0, other = 0, unknown = 0;
};
Loading g_now;
const Area* g_feeding = nullptr;  // la lista que se está pidiendo (g_areas solo cambia al cerrar una carga)
size_t g_next = 0;

double NowMs() {
  static const double perMs = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return static_cast<double>(f.QuadPart) / 1000;
  }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return static_cast<double>(t.QuadPart) / perMs;
}

uintptr_t ExeBase() { return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)); }

const Kind* KindOf(const void* onLoad) {
  for (int i = 0; i < g_kindCount; ++i)
    if (g_kinds[i].onLoad == onLoad) return &g_kinds[i];
  return nullptr;
}

char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c == '/' ? '\\' : c; }
bool SameText(const char* text, const char* lower, size_t n) {
  for (size_t i = 0; i < n; ++i)
    if (Lower(text[i]) != lower[i]) return false;
  return true;
}
// Dónde sigue la ruta después de esa carpeta ("field\"), o nullptr.
const char* After(const char* path, const char* folder) {
  const size_t n = strlen(folder);
  for (const char* p = path; *p; ++p)
    if ((p == path || p[-1] == ':' || Lower(p[-1]) == '\\') && SameText(p, folder, n)) return p + n;
  return nullptr;
}
// ...\field\S55_S_GRASSLAND_01\S55_S_GRASSLAND_01.elixir.gz: el mapa de una zona (no su _Obj ni su _env).
bool MapOf(const char* path, std::string& area) {
  const char* at = After(path, "field\\");
  if (!at) return false;
  size_t n = 0;
  while (at[n] && Lower(at[n]) != '\\') ++n;
  if (!at[n] || !n || n > 47) return false;
  std::string folder(at, n);
  for (char& c : folder) c = Lower(c);
  const char* file = at + n + 1;
  if (strlen(file) != n + 10 || !SameText(file, folder.c_str(), n) || !SameText(file + n, ".elixir.gz", 10))
    return false;
  area = folder;
  return true;
}
bool IsPerson(const char* path) { return After(path, "character\\") != nullptr; }

int StateOf(const uint8_t* file) { return *reinterpret_cast<const volatile int*>(file + kFileState); }

// --- La lista de cada zona, en disco. Se escribe en otro hilo para no detener al juego. ---
std::wstring g_path;
SRWLOCK g_writeLock = SRWLOCK_INIT;
std::string g_toWrite;
bool g_hasWrite = false, g_writing = false;

DWORD WINAPI Write(void*) {
  for (;;) {
    std::string text;
    AcquireSRWLockExclusive(&g_writeLock);
    const bool any = g_hasWrite;
    if (any) text.swap(g_toWrite);
    g_hasWrite = false;
    if (!any) g_writing = false;
    ReleaseSRWLockExclusive(&g_writeLock);
    if (!any) return 0;
    const std::wstring tmp = g_path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
      DWORD wrote = 0;
      ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &wrote, nullptr) && wrote == text.size();
      CloseHandle(h);
      ok = ok && MoveFileExW(tmp.c_str(), g_path.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    static bool told = false;
    if (!ok && !told && g_log) {
      told = true;
      g_log("Fixes: no se pudo escribir GalleryFixes-personajes.txt (error %lu); los personajes de cada zona se "
            "recuerdan solo mientras el juego siga abierto", GetLastError());
    }
  }
}

// zona \t función que lo arma (desde el inicio del exe, en hex) \t a/b \t archivo
void Save() {
  if (g_path.empty()) return;
  std::string text;
  char line[320];
  for (const Area& area : g_areas)
    for (const Ask& p : area.asks) {
      snprintf(line, sizeof line, "%s\t%llx\t%d/%d\t%s\n", area.name.c_str(),
               static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(p.onLoad) - ExeBase()), p.a, p.b,
               p.name.c_str());
      text += line;
    }
  AcquireSRWLockExclusive(&g_writeLock);
  g_toWrite.swap(text);
  g_hasWrite = true;
  const bool start = !g_writing;
  g_writing = true;
  ReleaseSRWLockExclusive(&g_writeLock);
  if (start && !QueueUserWorkItem(&Write, nullptr, WT_EXECUTEDEFAULT)) Write(nullptr);
}

Area* FindArea(const std::string& name) {
  for (Area& a : g_areas)
    if (a.name == name) return &a;
  return nullptr;
}

void Load(const wchar_t* gameDir) {
  if (!gameDir || !*gameDir) return;
  g_path = std::wstring(gameDir) + kListFile;
  HANDLE h = CreateFileW(g_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                         nullptr);
  if (h == INVALID_HANDLE_VALUE) return;
  std::string text;
  LARGE_INTEGER size{};
  if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (1 << 24)) {
    text.resize(static_cast<size_t>(size.QuadPart));
    DWORD got = 0;
    if (!ReadFile(h, text.data(), static_cast<DWORD>(text.size()), &got, nullptr)) got = 0;
    text.resize(got);
  }
  CloseHandle(h);
  for (size_t at = 0, end; at < text.size(); at = end + 1) {
    end = std::min(text.find('\n', at), text.size());
    std::string line = text.substr(at, end - at);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const size_t t1 = line.find('\t'), t2 = t1 == std::string::npos ? t1 : line.find('\t', t1 + 1),
                 t3 = t2 == std::string::npos ? t2 : line.find('\t', t2 + 1);
    if (t3 == std::string::npos || !t1 || t1 > 47) continue;
    Ask p{};
    p.onLoad = reinterpret_cast<const void*>(ExeBase() + static_cast<uintptr_t>(strtoull(&line[t1 + 1], nullptr, 16)));
    p.name = line.substr(t3 + 1);
    if (sscanf_s(&line[t2 + 1], "%d/%d", &p.a, &p.b) != 2 || !KindOf(p.onLoad) || p.name.size() >= kMaxName ||
        !IsPerson(p.name.c_str()))
      continue;
    const std::string name = line.substr(0, t1);
    Area* a = g_areas.empty() || g_areas.back().name != name ? FindArea(name) : &g_areas.back();
    if (!a) {
      if (g_areas.size() >= kMaxAreas) continue;
      g_areas.push_back({name, {}});
      a = &g_areas.back();
    }
    if (a->asks.size() < kMaxFiles) a->asks.push_back(std::move(p));
  }
}

// --- Pedir, soltar y apuntar ---

// Suelta lo que ya terminó de cargar; lo demás se queda para el siguiente pedido.
void Drop() {
  for (size_t i = g_drop.size(); i-- > 0;) {
    const int state = StateOf(g_drop[i]);
    if (state != kDone && state != kFailed) continue;
    uint8_t* const file = g_drop[i];
    g_drop[i] = g_drop.back();
    g_drop.pop_back();
    g_release(file);
  }
}

void Close() {
  if (!g_now.open) return;
  g_now.open = false;
  g_feeding = nullptr;
  int unused = 0;
  for (const Held& h : g_held) {
    unused += !h.used;
    g_drop.push_back(h.file);
  }
  g_held.clear();
  bool saved = false;
  if (g_on.load(std::memory_order_relaxed) && !g_now.asks.empty()) {
    Area* a = FindArea(g_now.area);
    if (!a && g_areas.size() < kMaxAreas) {
      g_areas.push_back({g_now.area, {}});
      a = &g_areas.back();
    }
    if (a && a->asks != g_now.asks) {
      a->asks = std::move(g_now.asks);
      Save();
      saved = true;
    }
  }
  const int total = g_now.ready + g_now.coming + g_now.other;
  if (g_log && (total || g_now.asked))
    g_log("Fixes: personajes de %s: el juego pidió %d archivos, el último a los %.0f ms de pedir el mapa; %d ya estaban, "
          "%d venían en camino y %d no se habían pedido antes%s; %d se pidieron de más%s%s",
          g_now.area.c_str(), total, total ? g_now.lastPerson - g_now.start : 0, g_now.ready, g_now.coming, g_now.other,
          g_now.asked ? "" : " (sin lista o apagado)", unused, saved ? "; lista apuntada" : "",
          g_now.unknown ? "; algunos se piden con una función que no se reconoce" : "");
}

bool Asked(const std::string& name) {
  for (const Ask& p : g_now.asks)
    if (p.name == name) return true;
  return false;
}

// Mete a la fila los que quepan.
void Feed() {
  if (!g_feeding || g_asking) return;
  if (!g_on.load(std::memory_order_relaxed)) {
    g_feeding = nullptr;
    return;
  }
  const auto* pending = reinterpret_cast<const volatile int*>(g_row + kRowPending);
  const int most = *reinterpret_cast<const int*>(g_row + kRowRoom) - kLeaveRoom;
  g_asking = true;
  while (g_next < g_feeding->asks.size() && *pending < most && !quitwait::Quitting()) {
    const Ask& p = g_feeding->asks[g_next++];
    if (Asked(p.name)) continue;  // el juego ya llegó a él
    const Kind* kind = KindOf(p.onLoad);
    uint8_t* file;
    if (kind->ask) {
      file = static_cast<uint8_t*>(kind->ask(p.name.c_str(), kRow, p.a));
    } else {
      alignas(16) uint8_t data[kModelData] = {};
      g_makeModel(data, p.a, p.b);
      file = static_cast<uint8_t*>(g_askModel(p.name.c_str(), kRow, data));
    }
    if (!file) continue;
    g_held.push_back({file, false});
    ++g_now.asked;
  }
  g_asking = false;
  if (g_next >= g_feeding->asks.size()) g_feeding = nullptr;
}

bool HkRowEmpty(int row) {
  if (g_thread.load(std::memory_order_relaxed) == GetCurrentThreadId()) Feed();
  return g_origRowEmpty(row);
}

void Note(const char* name, const void* onLoad, const void* data, uint8_t* file) {
  g_now.lastPerson = g_now.last;
  bool ours = false;
  for (Held& h : g_held)
    if (h.file == file) {
      ours = true;
      h.used = true;
      break;
    }
  if (!ours)
    ++g_now.other;
  else
    ++(StateOf(file) == kDone ? g_now.ready : g_now.coming);
  const Kind* kind = KindOf(onLoad);
  if (!kind || !data) {
    ++g_now.unknown;
    return;
  }
  if (g_now.asks.size() >= kMaxFiles || strlen(name) >= kMaxName) return;
  if (Asked(name)) return;
  Ask p{onLoad, 0, 0, name};
  std::memcpy(&p.a, static_cast<const uint8_t*>(data) + (kind->ask ? kind->value : kModelA), sizeof p.a);
  if (!kind->ask) std::memcpy(&p.b, static_cast<const uint8_t*>(data) + kModelB, sizeof p.b);
  g_now.asks.push_back(std::move(p));
}

void* HkRequest(const char* name, int row, void* onLoad, void* data, size_t size, int flags) {
  if (quitwait::Quitting()) return g_origRequest(name, row, onLoad, data, size, flags);
  const DWORD me = GetCurrentThreadId();
  DWORD owner = g_thread.load(std::memory_order_relaxed);
  std::string area;
  const bool map = name && (!owner || owner == me) && !(owner == me && g_asking) && MapOf(name, area);
  if (map && !owner) {
    if (g_thread.compare_exchange_strong(owner, me)) owner = me;
  }
  if (owner != me || g_asking || !name) return g_origRequest(name, row, onLoad, data, size, flags);
  const double now = NowMs();
  if (g_now.open && (map || now - g_now.last > kQuietMs || now - g_now.start > kLongestMs)) Close();
  if (map) {
    g_now = Loading{};
    g_now.open = true;
    g_now.area = area;
    g_now.start = now;
  }
  void* const file = g_origRequest(name, row, onLoad, data, size, flags);
  if (map && g_on.load(std::memory_order_relaxed)) {
    g_feeding = FindArea(area);
    g_next = 0;
  }
  Feed();
  if (g_now.open) {
    if (file && IsPerson(name)) {
      g_now.last = NowMs();
      Note(name, onLoad, data, static_cast<uint8_t*>(file));
    }
    g_now.last = NowMs();
  }
  if (!g_drop.empty()) Drop();
  return file;
}

}  // namespace

bool Find() {
  uint8_t* request = aob::FindUnique(kRequest);
  uint8_t* release = aob::FindUnique(kRelease);
  uint8_t* model = aob::FindUnique(kAskModel);
  uint8_t* make = aob::FindUnique(kMakeModel);
  uint8_t* rowEmpty = aob::FindUnique(kRowEmpty);
  if (!quitwait::Find() || !request || !release || !model || !make || !rowEmpty || aob::Rel32(model + kModelCall + 1) != request ||
      aob::Rel32(request + kRequestLock) != aob::Rel32(release + kReleaseLock))
    return false;
  g_kindCount = 0;
  for (const Shape& shape : kShapes) {
    bool any = false;
    for (uint8_t* at : aob::FindAll(shape.pattern))
      if (g_kindCount < kMaxKinds - 1 && aob::Rel32(at + shape.call + 1) == request) {
        g_kinds[g_kindCount++] = {aob::Rel32(at + shape.onLoad), reinterpret_cast<AskFn>(at), shape.value};
        any = true;
      }
    if (!any) return false;
  }
  g_kinds[g_kindCount++] = {aob::Rel32(model + kModelOnLoad), nullptr, 0};
  g_askModel = reinterpret_cast<AskModelFn>(model);
  g_makeModel = reinterpret_cast<MakeFn>(make);
  g_release = reinterpret_cast<ReleaseFn>(release);
  g_rowEmpty = rowEmpty;
  g_row = aob::Rel32(rowEmpty + kRowsAt) + kRow * kRowSize;
  g_request = request;
  return true;
}

bool Install(bool on, LogFn log, const wchar_t* gameDir) {
  if (!g_request) return false;
  g_log = log;
  g_on = on;
  Load(gameDir);
  if (MH_CreateHook(g_request, reinterpret_cast<void*>(&HkRequest), reinterpret_cast<void**>(&g_origRequest)) != MH_OK)
    return false;
  if (MH_CreateHook(g_rowEmpty, reinterpret_cast<void*>(&HkRowEmpty), reinterpret_cast<void**>(&g_origRowEmpty)) !=
          MH_OK ||
      MH_EnableHook(g_rowEmpty) != MH_OK || MH_EnableHook(g_request) != MH_OK) {
    MH_RemoveHook(g_rowEmpty);
    MH_RemoveHook(g_request);
    return false;
  }
  if (log)
    log("Fixes: los personajes de cada zona se piden junto con su mapa (pedir exe+0x%llX, soltar exe+0x%llX, %d formas "
        "de pedir; %zu zonas apuntadas)",
        static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_request) - ExeBase()),
        static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_release) - ExeBase()), g_kindCount, g_areas.size());
  return true;
}

void Enable(bool on) { g_on = on; }

}  // namespace earlychars
