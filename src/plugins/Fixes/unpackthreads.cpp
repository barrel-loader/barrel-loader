// Los archivos comprimidos se abren con varios hilos.
//
// Casi todo un cambio de zona en Firis es una sola espera: la del archivo del
// mapa (<mapa>.elixir.gz, de 21 a 158 MB). Medido en Steam el 2026-12-25: 205 ms
// el atelier, 1027 ms S02, 1371 ms S29. El archivo son miles de trozos zlib que
// no dependen uno del otro, y el lector del juego ya sabe repartirlos entre
// varios hilos, pero siempre lo abre con uno.
//
// Cómo es (igual en 1.00 y 1.02, solo cambian las direcciones):
//   Abrir(this, ruta, info, archivo, lector)   lee el archivo completo a memoria
//     (archivo: +0x18 tamaño) y, si viene comprimido, llama
//     Preparar(lector, 0x8000, 1, asignador, 0)   ese 1 = cuántos hilos
//   lector: +0x20 -> un puesto de 0x40 bytes por hilo, +0x2C cuántos.
//   Cada puesto tiene su trozo, su hilo y su salida; quien lee va tomando los
//   puestos en orden, así que los datos salen iguales con cualquier número.
//   Cerrar(lector) espera y cierra todos los hilos.
//
// El plugin cambia ese 1 solo en esa llamada (Preparar tiene otro uso en el
// juego, que se queda igual). Los archivos chicos siguen con pocos hilos:
// prender un hilo cuesta más que descomprimir un par de trozos.
//
// Una trampa: Preparar deja sin limpiar en cada puesto cuánto se ha leído
// (+0x20) y cuánto hay (+0x28); si la memoria venía sucia, el puesto se da por
// ocupado y no se llena. El plugin los pone en cero, como hace el juego al reusar
// un lector.
//
// En Sophie el lector es el mismo, con dos diferencias. El hilo que descomprime
// corre con la prioridad más alta de Windows (ajustes +0 = 6); con uno no importa,
// pero varios así le quitarían la PC al juego, por eso cuando son varios van con la
// normal, como en Firis. Y Abrir ya lo engancha nopopin.cpp para medir las cargas:
// un sitio solo admite un gancho por DLL, así que el de aquí se encadena al suyo.
//
// Lydie es como Sophie (prioridad 6), con Abrir en otro orden y un dato más al final:
// cómo abrir el archivo. Sus mapas principales vienen sin comprimir; esto le sirve a
// los _obj y _env de cada zona y a los personajes.
#include "unpackthreads.h"

#include <windows.h>

#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>

#include <MinHook.h>

#include "aob.h"
#include "loadprofile.h"

namespace unpackthreads {
namespace {

// Sin sus primeros bytes, que pueden tener ya el gancho de nopopin.cpp.
struct OpenAt {
  const char* pattern;
  size_t from, read;  // `read` = desde Abrir, el rel32 de "leer el archivo a memoria"
};
constexpr OpenAt kOpens[] = {
    {"45 33 FF 49 8B F1 49 8B D8 4C 89 7C 24 20 48 8B F9 48 8B CE 45 8D 4F 02 45 8D 47 01 E8", 0xD, 0x2A},  // Firis y Sophie
    {"57 41 56 41 57 48 83 EC 70 8B AC 24 B8 00 00 00 49 8B F9 45 33 FF 49 8B D8 48 8B F1 4C 89 7C 24 20 83 CD 01 "
     "48 8B CF 44 8B C5 4C 8B F2 45 8D 4F 02 E8",
     0xF, 0x41},  // Lydie
};
// La llamada a Preparar dentro de Abrir.
struct Site {
  const char* pattern;
  size_t fromOpen, prepare;  // `prepare` = el rel32 de la llamada
};
constexpr Site kSites[] = {
    {"BA 00 80 00 00 4C 8B 0D ?? ?? ?? ?? 48 8B CD 41 B8 01 00 00 00 4C 89 7C 24 20 E8 ?? ?? ?? ?? "
     "41 B8 00 50 00 00 48 8B D6 48 8B CD E8",
     0x95, 0x1B},  // Firis
    {"4C 8B 0D ?? ?? ?? ?? 48 8B CD BA 00 80 00 00 48 C7 44 24 38 00 80 00 00 41 B8 01 00 00 00 44 89 7C 24 40 "
     "4C 89 7C 24 48 C7 44 24 30 06 00 00 00 48 89 44 24 20 E8 ?? ?? ?? ?? 41 B8 00 50 00 00 48 8B D6 48 8B CD E8",
     0x9A, 0x36},  // Sophie
    {"4C 8B 0D ?? ?? ?? ?? 48 8B CD BA 00 80 00 00 48 C7 44 24 38 00 80 00 00 41 B8 01 00 00 00 44 89 7C 24 40 "
     "4C 89 7C 24 48 C7 44 24 30 06 00 00 00 48 89 44 24 20 E8 ?? ?? ?? ?? 41 B8 00 50 00 00 48 8B D7 48 8B CD E8",
     0xDE, 0x36},  // Lydie
};
// Dentro de Preparar: Cerrar(lector) al empezar, guardar los puestos y cuántos son.
constexpr const char* kPrepareClose = "FF 50 08 48 8B CF E8 ?? ?? ?? ?? 48 85 DB";
constexpr size_t kPrepareToClose = 7;
constexpr const char* kPrepareSlots = "48 89 47 20";
constexpr const char* kPrepareCount = "89 77 2C";
// Dentro de "leer el archivo": guardar el tamaño.
constexpr const char* kReadSize = "48 89 43 18 48 85 C0";

constexpr size_t kFileSize = 0x18;
constexpr size_t kReaderSlots = 0x20, kReaderCount = 0x2C;
// Los ajustes de los hilos: +0 prioridad (3 = la normal), +8 pila, +0x10 y +0x18 núcleos.
constexpr size_t kSettings = 0x20;
constexpr int kNormalPriority = 3;
constexpr size_t kSlot = 0x40, kSlotRead = 0x20, kSlotReady = 0x28;

constexpr uint32_t kMaxThreads = 8;
constexpr uint64_t kBytesPerThread = 64 * 1024;  // comprimidos; con menos no conviene otro hilo
constexpr uint64_t kLogFrom = 1024 * 1024;

// `flags` solo existe en Lydie; en los otros pasa de largo lo que haya en la pila.
using OpenFn = char (*)(void* self, const char* path, void* info, uint8_t* file, uint8_t* reader, int flags);
using PrepareFn = char (*)(uint8_t* reader, uint32_t chunk, uint32_t threads, void* alloc, void* settings);
using CloseFn = void (*)(uint8_t* reader);

uint8_t *g_open = nullptr, *g_prepare = nullptr, *g_close = nullptr, *g_return = nullptr;
OpenFn g_openGame = nullptr;
PrepareFn g_prepareGame = nullptr;
CloseFn g_closeGame = nullptr;
LogFn g_log = nullptr;
std::atomic<bool> g_on{false};
uint32_t g_max = 1;

// El archivo que este hilo está abriendo, y el que abrió y todavía no cierra.
struct Opening {
  const uint8_t* file;
  const uint8_t* reader;
};
struct Timed {
  const uint8_t* reader;
  LARGE_INTEGER start;
  uint64_t size;
  uint32_t threads;  // 0 = venía sin comprimir
  double openMs;     // leerlo del disco
  char name[64];
};
thread_local Opening t_opening{};
thread_local Timed t_timed{};

uint64_t FileSize(const uint8_t* file) {
  uint64_t size;
  std::memcpy(&size, file + kFileSize, sizeof size);
  return size;
}

uint32_t ThreadsFor(uint64_t size) {
  return static_cast<uint32_t>(std::clamp<uint64_t>(size / kBytesPerThread, 1, g_max));
}

char HkPrepare(uint8_t* reader, uint32_t chunk, uint32_t threads, void* alloc, void* settings) {
  const Opening now = t_opening;
  if (_ReturnAddress() != g_return || threads != 1 || !now.file || now.reader != reader)
    return g_prepareGame(reader, chunk, threads, alloc, settings);
  t_timed.threads = 1;
  if (!g_on.load(std::memory_order_relaxed)) return g_prepareGame(reader, chunk, 1, alloc, settings);
  // Sin memoria para tantos hilos: con uno, como el juego (Preparar ya soltó lo que pidió).
  const uint32_t want = ThreadsFor(FileSize(now.file));
  alignas(8) uint8_t normal[kSettings];
  void* several = settings;
  if (settings && want > 1) {
    std::memcpy(normal, settings, sizeof normal);
    std::memcpy(normal, &kNormalPriority, sizeof kNormalPriority);
    several = normal;
  }
  if (!g_prepareGame(reader, chunk, want, alloc, several) &&
      (want == 1 || !g_prepareGame(reader, chunk, 1, alloc, settings)))
    return 0;
  uint8_t* slots;
  std::memcpy(&slots, reader + kReaderSlots, sizeof slots);
  std::memcpy(&t_timed.threads, reader + kReaderCount, sizeof t_timed.threads);
  for (uint32_t i = 0; slots && i < t_timed.threads; ++i) {
    std::memset(slots + i * kSlot + kSlotRead, 0, 8);
    std::memset(slots + i * kSlot + kSlotReady, 0, 8);
  }
  return 1;
}

// ...Field\<mapa>\<archivo>, con "RES:", otra carpeta o nada antes.
bool IsMap(const char* path) {
  for (const char* c = path; *c; ++c)
    if ((c == path || c[-1] == '\\' || c[-1] == '/' || c[-1] == ':') && !_strnicmp(c, "field", 5) &&
        (c[5] == '\\' || c[5] == '/'))
      return true;
  return false;
}

char HkOpen(void* self, const char* path, void* info, uint8_t* file, uint8_t* reader, int flags) {
  t_opening = {file, reader};
  t_timed.reader = nullptr;
  t_timed.threads = 0;
  LARGE_INTEGER start;
  QueryPerformanceCounter(&start);
  const char* name = path;
  for (const char* c = path; *c; ++c)
    if (*c == '\\' || *c == '/') name = c + 1;
  if (g_closeGame && IsMap(path)) loadprofile::Trigger(name);
  const char ok = g_openGame(self, path, info, file, reader, flags);
  t_opening = {};
  // Preparar llama a Cerrar al empezar, así que se apunta hasta aquí.
  if (ok && g_closeGame && FileSize(file) >= kLogFrom) {
    LARGE_INTEGER end, freq;
    QueryPerformanceCounter(&end);
    QueryPerformanceFrequency(&freq);
    t_timed.openMs = 1000.0 * (end.QuadPart - start.QuadPart) / freq.QuadPart;
    t_timed.start = start;
    t_timed.size = FileSize(file);
    strncpy_s(t_timed.name, name, _TRUNCATE);
    t_timed.reader = reader;
  }
  return ok;
}

void HkClose(uint8_t* reader) {
  g_closeGame(reader);
  if (!reader || t_timed.reader != reader) return;
  t_timed.reader = nullptr;
  LARGE_INTEGER end, freq;
  QueryPerformanceCounter(&end);
  QueryPerformanceFrequency(&freq);
  const double total = 1000.0 * (end.QuadPart - t_timed.start.QuadPart) / freq.QuadPart;
  if (t_timed.threads)
    g_log("Fixes: %s (%.1f MB) leído y armado en %.0f ms con %u hilo(s); %.0f ms fueron leerlo", t_timed.name,
          t_timed.size / 1e6, total, t_timed.threads, t_timed.openMs);
  else
    g_log("Fixes: %s (%.1f MB, sin comprimir) leído y armado en %.0f ms; %.0f ms fueron leerlo", t_timed.name,
          t_timed.size / 1e6, total, t_timed.openMs);
}

template <typename T>
bool Hook(uint8_t* at, T* to, T** game) {
  return MH_CreateHook(at, reinterpret_cast<void*>(to), reinterpret_cast<void**>(game)) == MH_OK;
}

}  // namespace

bool Find() {
  uint8_t *open = nullptr, *read = nullptr;
  for (const OpenAt& o : kOpens)
    if (uint8_t* at = open ? nullptr : aob::FindUnique(o.pattern)) {
      open = at - o.from;
      read = aob::Rel32(open + o.read);
    }
  if (!open) return false;
  uint8_t* call = nullptr;
  for (const Site& s : kSites)
    if (uint8_t* at = aob::FindUnique(s.pattern); at && at == open + s.fromOpen) call = at + s.prepare;
  if (!call) return false;
  uint8_t* prepare = aob::Rel32(call);
  if (!aob::FindIn(read, 0x120, kReadSize) || !aob::FindIn(prepare, 0x140, kPrepareSlots) ||
      !aob::FindIn(prepare, 0x140, kPrepareCount))
    return false;
  uint8_t* close = aob::FindIn(prepare, 0x80, kPrepareClose);
  if (!close) return false;
  g_open = open;
  g_prepare = prepare;
  g_close = aob::Rel32(close + kPrepareToClose);
  g_return = call + 4;
  return true;
}

bool Install(bool on, LogFn log, bool times, ChainFn chain) {
  if (!g_open) return false;
  g_log = log;
  // Uno se queda para quien lee: el juego revisa sin parar si ya hay datos.
  g_max = std::clamp<uint32_t>(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS), 2, kMaxThreads + 1) - 1;
  if (!Hook(g_prepare, &HkPrepare, &g_prepareGame)) return false;
  // Antes de encadenar, que ya puede haber cargas pasando por aquí.
  if (MH_EnableHook(g_prepare) != MH_OK) {
    MH_RemoveHook(g_prepare);
    return false;
  }
  const bool chained = chain && chain(reinterpret_cast<void*>(&HkOpen), reinterpret_cast<void**>(&g_openGame));
  if (!chained && (!Hook(g_open, &HkOpen, &g_openGame) || MH_EnableHook(g_open) != MH_OK)) {
    MH_RemoveHook(g_open);
    MH_RemoveHook(g_prepare);
    return false;
  }
  if (times && (!Hook(g_close, &HkClose, &g_closeGame) || MH_EnableHook(g_close) != MH_OK)) {
    MH_RemoveHook(g_close);
    g_closeGame = nullptr;
  }
  g_on.store(on);
  if (g_closeGame) loadprofile::Start(log);
  if (g_log) {
    const auto* exe = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    g_log("Fixes: archivos comprimidos: abrir exe+0x%llX, preparar exe+0x%llX, cerrar exe+0x%llX; hasta %u hilos",
          static_cast<unsigned long long>(g_open - exe), static_cast<unsigned long long>(g_prepare - exe),
          static_cast<unsigned long long>(g_close - exe), g_max);
  }
  return true;
}

void Enable(bool on) { g_on.store(on); }

}  // namespace unpackthreads
