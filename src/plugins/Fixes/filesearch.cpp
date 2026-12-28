// Buscar los archivos de un personaje sin recorrer todos los del juego (Firis).
//
// Al preparar cada persona, monstruo o planta, el juego pregunta qué archivos hay
// con cierto nombre ("...\<carpeta>\<nombre>*.<ext>"). La función que contesta
// recorre la tabla completa de cada PAK y parte cada nombre en carpeta, nombre y
// extensión, letra por letra. Medido en Steam el 2026-12-25 (muestras del hilo
// principal): 500 ms de los 1115 de entrar a S03, 350 en S01 y 200 en S07.
//
//   Listar(pak, patrón, vector<string>*)
//     pak: +0x10 -> cabecera (+4 cuántos archivos), +0x18 -> entradas de 0xA8 (el
//     nombre al principio, 0x80). No usa nada más del PAK.
//   Un archivo sale si su carpeta es idéntica y su nombre y extensión casan.
//
// El plugin hace una sola vez, por PAK, la lista de entradas de cada carpeta. Luego
// corre la misma función del juego, pero sobre un PAK de mentiras que solo tiene las
// de la carpeta que se pide y en su mismo orden: lo que sale es idéntico.
// Con cualquier cosa rara (nombre que no cabe, que no es ASCII) busca el juego solo.
#include "filesearch.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <MinHook.h>

#include "aob.h"
#include "loadprofile.h"

namespace filesearch {
namespace {

constexpr const char* kList =
    "48 8B C4 55 41 56 41 57 48 8D A8 18 FB FF FF 48 81 EC D0 05 00 00 48 C7 45 B0 FE FF FF FF 48 89 58 08 48 89 70 10 "
    "48 89 78 18 4D 8B F0 48 8B FA 48 8B F1";
constexpr size_t kListSize = 0x3D0;
// Dentro: el patrón, como ruta completa: Raíz("ROOT:"); Convertir(patrón, a, 0x100); Cambiar(a, raíz, "").
constexpr const char* kPath =
    "48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D8 41 B8 00 01 00 00 48 8D 55 C0 48 8B CF E8 ?? ?? ?? ?? "
    "4C 8D 05 ?? ?? ?? ?? 48 8B D3 48 8D 4D C0 E8";
constexpr size_t kRootName = 3, kRoot = 8, kConvert = 0x1D, kEmpty = 0x24, kReplace = 0x30;
// El recorrido: cuántos y cuál.
constexpr const char* kCount = "48 8B 46 10 44 39 78 04";
constexpr const char* kEntryAt = "48 69 D8 A8 00 00 00 48 03 5E 18";

constexpr size_t kPakHeader = 0x10, kPakEntries = 0x18, kPakUsed = 0x20, kHeaderCount = 4;
constexpr size_t kEntry = 0xA8, kName = 0x80;
constexpr size_t kPart = 0x80;       // lo que cabe de carpeta, nombre y extensión
constexpr size_t kPathSize = 0x100;  // lo que cabe del patrón

using ListFn = void (*)(const uint8_t* pak, const char* pattern, void* out);
using RootFn = const char* (*)(const char* name);
using ConvertFn = char (*)(const char* from, char* to, uint32_t size);
using ReplaceFn = char* (*)(char* text, const char* what, const char* with);

struct Index {
  const uint8_t* pak;
  const uint8_t* entries;
  uint32_t count;
  bool usable;
  std::unordered_map<std::string_view, std::vector<uint32_t>> folders;  // los textos son los de las entradas
};

uint8_t* g_list = nullptr;
ListFn g_listGame = nullptr;
RootFn g_root = nullptr;
ConvertFn g_convert = nullptr;
ReplaceFn g_replace = nullptr;
const char *g_rootName = nullptr, *g_empty = nullptr;
LogFn g_log = nullptr;
bool g_samples = false;
std::atomic<bool> g_on{false};
SRWLOCK g_lock = SRWLOCK_INIT, g_turn = SRWLOCK_INIT;
std::vector<std::shared_ptr<const Index>> g_index;

// La carpeta con su última diagonal, como la saca _splitpath_s. false = algo no cabe o no es ASCII.
bool Folder(const char* path, size_t limit, std::string_view* folder) {
  const size_t n = strnlen(path, limit);
  if (n == limit) return false;
  size_t from = n > 1 && path[1] == ':' ? 2 : 0, to = from, dot = n;
  for (size_t i = from; i < n; ++i) {
    if (static_cast<uint8_t>(path[i]) >= 0x80) return false;
    if (path[i] == '\\' || path[i] == '/') to = i + 1, dot = n;
    if (path[i] == '.') dot = i;
  }
  if (to - from >= kPart || dot - to >= kPart || n - dot >= kPart) return false;
  *folder = {path + from, to - from};
  return true;
}

std::shared_ptr<const Index> Build(const uint8_t* pak, const uint8_t* entries, uint32_t count) {
  auto x = std::make_shared<Index>(Index{pak, entries, count, true, {}});
  for (uint32_t i = 0; i < count; ++i) {
    std::string_view folder;
    if (!Folder(reinterpret_cast<const char*>(entries + i * kEntry), kName, &folder)) {
      x->usable = false;
      x->folders.clear();
      break;
    }
    x->folders[folder].push_back(i);
  }
  return x;
}

std::shared_ptr<const Index> IndexOf(const uint8_t* pak, const uint8_t* entries, uint32_t count) {
  const auto same = [&](const Index& x) { return x.pak == pak && x.entries == entries && x.count == count; };
  std::shared_ptr<const Index> found;
  AcquireSRWLockShared(&g_lock);
  for (const auto& x : g_index)
    if (same(*x)) found = x;
  ReleaseSRWLockShared(&g_lock);
  if (found) return found;
  AcquireSRWLockExclusive(&g_lock);
  for (const auto& x : g_index)
    if (same(*x)) found = x;
  if (!found) {
    LARGE_INTEGER a, b, f;
    QueryPerformanceCounter(&a);
    found = Build(pak, entries, count);
    QueryPerformanceCounter(&b);
    QueryPerformanceFrequency(&f);
    std::erase_if(g_index, [&](const auto& x) { return x->pak == pak; });
    g_index.push_back(found);
    if (g_log)
      g_log(found->usable ? "Fixes: índice de archivos: %u archivos en %zu carpetas, %.1f ms"
                          : "Fixes: índice de archivos: un nombre raro entre %u archivos (%zu, %.1f ms); busca el juego",
            count, found->folders.size(), 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart);
  }
  ReleaseSRWLockExclusive(&g_lock);
  return found;
}

template <typename T>
T At(const uint8_t* p, size_t offset) {
  T v;
  std::memcpy(&v, p + offset, sizeof v);
  return v;
}

// La función del juego arma parte de cada resultado en una variable global: dos hilos
// a la vez los cruzan (también sin plugin). Por turnos no.
void Ask(const uint8_t* pak, const char* pattern, void* out) {
  AcquireSRWLockExclusive(&g_turn);
  g_listGame(pak, pattern, out);
  ReleaseSRWLockExclusive(&g_turn);
}

void HkList(const uint8_t* pak, const char* pattern, void* out) {
  if (g_samples) loadprofile::Trigger("personajes");
  if (!g_on.load(std::memory_order_relaxed) || !pattern || !out) return Ask(pak, pattern, out);
  const auto* header = At<const uint8_t*>(pak, kPakHeader);
  const auto* entries = At<const uint8_t*>(pak, kPakEntries);
  if (!header || !entries) return Ask(pak, pattern, out);

  char path[kPathSize + 1] = {};
  g_convert(pattern, path, kPathSize);
  g_replace(path, g_root(g_rootName), g_empty);
  std::string_view folder;
  if (!Folder(path, kPathSize, &folder)) return Ask(pak, pattern, out);
  const auto index = IndexOf(pak, entries, At<uint32_t>(header, kHeaderCount));
  if (!index->usable) return Ask(pak, pattern, out);

  uint8_t fakePak[kPakUsed], fakeHeader[0x10];
  std::memcpy(fakePak, pak, sizeof fakePak);
  std::memcpy(fakeHeader, header, sizeof fakeHeader);
  std::vector<uint8_t> some;
  uint32_t count = 0;
  if (const auto it = index->folders.find(folder); it != index->folders.end()) {
    count = static_cast<uint32_t>(it->second.size());
    some.resize(count * kEntry);
    for (uint32_t i = 0; i < count; ++i) std::memcpy(&some[i * kEntry], entries + it->second[i] * kEntry, kEntry);
  }
  const uint8_t *fakeHeaderAt = fakeHeader, *someAt = some.data();
  std::memcpy(fakeHeader + kHeaderCount, &count, sizeof count);
  std::memcpy(fakePak + kPakHeader, &fakeHeaderAt, sizeof fakeHeaderAt);
  std::memcpy(fakePak + kPakEntries, &someAt, sizeof someAt);
  Ask(fakePak, pattern, out);
}

}  // namespace

bool Find() {
  uint8_t* list = aob::FindUnique(kList);
  if (!list) return false;
  uint8_t* path = aob::FindIn(list, kListSize, kPath);
  if (!path || !aob::FindIn(list, kListSize, kCount) || !aob::FindIn(list, kListSize, kEntryAt)) return false;
  g_list = list;
  g_rootName = reinterpret_cast<const char*>(aob::Rel32(path + kRootName));
  g_root = reinterpret_cast<RootFn>(aob::Rel32(path + kRoot));
  g_convert = reinterpret_cast<ConvertFn>(aob::Rel32(path + kConvert));
  g_empty = reinterpret_cast<const char*>(aob::Rel32(path + kEmpty));
  g_replace = reinterpret_cast<ReplaceFn>(aob::Rel32(path + kReplace));
  return !std::strcmp(g_rootName, "ROOT:") && !*g_empty;
}

bool Install(bool on, LogFn log, bool samples) {
  if (!g_list) return false;
  g_log = log;
  g_samples = samples;
  if (MH_CreateHook(g_list, reinterpret_cast<void*>(&HkList), reinterpret_cast<void**>(&g_listGame)) != MH_OK ||
      MH_EnableHook(g_list) != MH_OK) {
    MH_RemoveHook(g_list);
    return false;
  }
  g_on.store(on);
  if (g_log)
    g_log("Fixes: búsqueda de archivos por carpeta en exe+0x%llX",
          static_cast<unsigned long long>(g_list - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))));
  return true;
}

void Enable(bool on) { g_on.store(on); }

}  // namespace filesearch
