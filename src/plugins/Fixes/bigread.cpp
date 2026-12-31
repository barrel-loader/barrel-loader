// Los mapas grandes se leen del disco con varios hilos (Firis y Lydie).
//
// S01, S03, S40, S41 y S42 traen el mapa sin comprimir, de 200 a 500 MB, y ahí los
// hilos de unpackthreads.cpp no ayudan: lo que tarda es leerlo. Medido con S03 (230
// MB) en un SSD NVMe el 2026-12-25: 208 ms la primera vez y 109 si Windows ya lo
// tenía en memoria; con 4 hilos y sin descifrar, 82 y 37. En Lydie todos los mapas
// vienen así, de unos 115 MB: S55, 98 y 47 ms; con 4 hilos, 49 y 23.
//
//   Sacar(pak, nombre, tamaño*)   (pak: +0x10 cabecera de 16 bytes, +0x28 ruta)
//     Abrir(f, ruta); Ir(f, dónde); Leer(f, destino, 0, tamaño)
//     Descifrar(destino, clave, destino, tamaño, 20)
//
// El juego sigue decidiendo qué se lee, de dónde y a qué memoria. El plugin apunta a
// dónde fue y hace esa sola lectura con sus propios accesos al mismo PAK. Antes revisa
// que la cabecera sea la de ese PAK, y después, que el principio sea igual a lo que lee
// el juego. Si algo no sale bien, lee el juego como siempre.
// En un disco duro, varios hilos harían brincar la aguja: solo en discos sin partes
// móviles.
//
// Descifrar es un XOR con la clave de 20 bytes. Los archivos sin cifrar tienen la clave
// en ceros y el juego los recorre igual, para dejarlos como estaban: eso se salta.
#include "bigread.h"

#include <windows.h>

#include <intrin.h>
#include <winioctl.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

#include <MinHook.h>

#include "aob.h"

namespace bigread {
namespace {

constexpr const char* kGet =
    "48 8B C4 57 41 56 41 57 48 81 EC ?? ?? 00 00 48 C7 44 24 50 FE FF FF FF 48 89 58 08 48 89 68 10 48 89 70 18 "
    "4D 8B F8 48 8B FA 4C 8B F1";
constexpr size_t kGetSize = 0x200;
constexpr const char* kSite =
    "48 8D 57 10 48 8D 4C 24 30 E8 ?? ?? ?? ?? 4C 63 8B 80 00 00 00 45 33 C0 48 8B D6 48 8D 4C 24 30 E8 ?? ?? ?? ?? "
    "49 8B 46 10 F6 40 0C 01 74 ?? 4C 63 8B 80 00 00 00 48 8D 93 84 00 00 00 48 C7 44 24 20 14 00 00 00 4C 8B C6 "
    "48 8B CE E8";
constexpr size_t kSeek = 0x0A, kRead = 0x21, kDecode = 0x4D;  // los rel32 de cada llamada

constexpr size_t kPakHeader = 0x10, kPakPath = 0x28, kPakPathMax = 0x40, kHeaderSize = 0x10;
constexpr size_t kKey = 20;
constexpr size_t kFrom = 16u << 20;   // con menos no conviene
constexpr size_t kChunk = 4u << 20;
constexpr size_t kProbe = 4096;
constexpr int kThreads = 4;

using GetFn = void* (*)(uint8_t* pak, const char* name, int* size);
using SeekFn = uint64_t (*)(void* file, uint64_t to);
using ReadFn = size_t (*)(void* file, uint8_t* to, size_t offset, size_t size);
using DecodeFn = void (*)(const uint8_t* from, const uint8_t* key, uint8_t* to, size_t size, size_t keySize);

uint8_t *g_get = nullptr, *g_seek = nullptr, *g_read = nullptr, *g_decode = nullptr;
uint8_t *g_seekReturn = nullptr, *g_readReturn = nullptr;
GetFn g_getGame = nullptr;
SeekFn g_seekGame = nullptr;
ReadFn g_readGame = nullptr;
DecodeFn g_decodeGame = nullptr;
LogFn g_log = nullptr;
std::wstring g_dir;
std::atomic<bool> g_on{false}, g_told{false};

thread_local const uint8_t* t_pak = nullptr;
thread_local uint64_t t_at = 0;  // 0 = no se sabe

bool ReadAt(HANDLE h, uint64_t at, uint8_t* to, size_t size) {
  while (size) {
    OVERLAPPED o{};
    o.Offset = static_cast<DWORD>(at);
    o.OffsetHigh = static_cast<DWORD>(at >> 32);
    DWORD got = 0;
    if (!ReadFile(h, to, static_cast<DWORD>(std::min<size_t>(size, kChunk)), &got, &o) || !got) return false;
    at += got, to += got, size -= got;
  }
  return true;
}

// Un SSD: Windows dice que ir de un lado a otro no cuesta.
bool NoSeekPenalty(const std::wstring& path) {
  wchar_t root[MAX_PATH], volume[64];
  if (!GetVolumePathNameW(path.c_str(), root, MAX_PATH) || !GetVolumeNameForVolumeMountPointW(root, volume, 64))
    return false;
  std::wstring device = volume;
  if (!device.empty() && device.back() == L'\\') device.pop_back();
  HANDLE h = CreateFileW(device.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  STORAGE_PROPERTY_QUERY q{};
  q.PropertyId = StorageDeviceSeekPenaltyProperty;
  q.QueryType = PropertyStandardQuery;
  DEVICE_SEEK_PENALTY_DESCRIPTOR d{};
  DWORD got = 0;
  const bool ok = DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, &d, sizeof d, &got, nullptr) &&
                  got >= sizeof d && !d.IncursSeekPenalty;
  CloseHandle(h);
  return ok;
}

// ¿Conviene en el disco del juego? Se pregunta una vez.
bool GoodDisk() {
  static const bool good = NoSeekPenalty(g_dir);
  return good;
}

HANDLE Open(const std::wstring& path) {
  return CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                     OPEN_EXISTING, 0, nullptr);
}

// ¿Es el PAK que tiene abierto el juego y le caben esos datos?
bool Same(HANDLE h, const uint8_t* header, uint64_t end) {
  uint8_t mine[kHeaderSize];
  LARGE_INTEGER size;
  return GetFileSizeEx(h, &size) && static_cast<uint64_t>(size.QuadPart) >= end && ReadAt(h, 0, mine, sizeof mine) &&
         !std::memcmp(mine, header, sizeof mine);
}

// La ruta del PAK como la guarda el juego puede traer un alias ("ROOT:") o ser relativa.
std::wstring Locate(const uint8_t* pak, uint64_t end) {
  const auto* text = reinterpret_cast<const char*>(pak + kPakPath);
  const size_t n = strnlen(text, kPakPathMax);
  const uint8_t* header;
  std::memcpy(&header, pak + kPakHeader, sizeof header);
  if (!n || n == kPakPathMax || !header) return {};
  std::wstring path;
  for (size_t i = 0; i < n; ++i) {
    if (static_cast<uint8_t>(text[i]) >= 0x80) return {};
    path += text[i] == '/' ? L'\\' : static_cast<wchar_t>(text[i]);
  }
  std::wstring after = path.substr(path.find_last_of(L':') + 1);
  after.erase(0, after.find_first_not_of(L'\\'));
  const std::wstring tries[] = {g_dir + after, g_dir + L"Data\\" + path.substr(path.find_last_of(L"\\:") + 1), path};
  for (const std::wstring& t : tries) {
    HANDLE h = Open(t);
    if (h == INVALID_HANDLE_VALUE) continue;
    const bool same = Same(h, header, end);
    CloseHandle(h);
    if (same) return t;
  }
  return {};
}

struct Job {
  std::wstring path;
  uint64_t at;
  uint8_t* to;
  size_t size;
  std::atomic<size_t> next{0};
  std::atomic<bool> failed{false};
};

DWORD WINAPI Work(void* p) {
  Job& job = *static_cast<Job*>(p);
  HANDLE h = Open(job.path);
  if (h == INVALID_HANDLE_VALUE) {
    job.failed = true;
    return 0;
  }
  for (size_t o; !job.failed && (o = job.next.fetch_add(kChunk)) < job.size;)
    if (!ReadAt(h, job.at + o, job.to + o, std::min(kChunk, job.size - o))) job.failed = true;
  CloseHandle(h);
  return 0;
}

bool ReadTogether(const std::wstring& path, uint64_t at, uint8_t* to, size_t size) {
  Job job{path, at, to, size};
  HANDLE threads[kThreads - 1];
  DWORD n = 0;
  for (int i = 0; i < kThreads - 1; ++i)
    if (HANDLE h = CreateThread(nullptr, 0, &Work, &job, 0, nullptr)) threads[n++] = h;
  Work(&job);
  if (n) WaitForMultipleObjects(n, threads, TRUE, INFINITE);
  for (DWORD i = 0; i < n; ++i) CloseHandle(threads[i]);
  return !job.failed;
}

void* HkGet(uint8_t* pak, const char* name, int* size) {
  const uint8_t* const before = t_pak;
  t_pak = pak;
  t_at = 0;
  void* const ret = g_getGame(pak, name, size);
  t_pak = before;
  return ret;
}

uint64_t HkSeek(void* file, uint64_t to) {
  if (_ReturnAddress() == g_seekReturn) t_at = to;
  return g_seekGame(file, to);
}

size_t HkRead(void* file, uint8_t* to, size_t offset, size_t size) {
  if (_ReturnAddress() != g_readReturn || !g_on.load(std::memory_order_relaxed) || !t_pak || !t_at || !to || offset ||
      size < kFrom || size > INT32_MAX || !GoodDisk())
    return g_readGame(file, to, offset, size);
  const uint64_t at = t_at;
  t_at = 0;
  const std::wstring path = Locate(t_pak, at + size);
  if (path.empty()) {
    if (g_log && !g_told.exchange(true))
      g_log("Fixes: no se encontró aparte el PAK \"%.60s\"; los mapas grandes los lee el juego",
            reinterpret_cast<const char*>(t_pak + kPakPath));
    return g_readGame(file, to, offset, size);
  }
  // El principio, leído por el juego de donde él está parado.
  uint8_t probe[kProbe];
  const bool probed = g_readGame(file, probe, 0, kProbe) == kProbe;
  if (probed && ReadTogether(path, at, to, size) && !std::memcmp(probe, to, kProbe)) return size;
  if (g_log && !g_told.exchange(true))
    g_log("Fixes: un mapa grande no salió igual leído con varios hilos; lo lee el juego");
  g_seekGame(file, at);
  return g_readGame(file, to, offset, size);
}

void HkDecode(const uint8_t* from, const uint8_t* key, uint8_t* to, size_t size, size_t keySize) {
  static constexpr uint8_t kZero[kKey] = {};
  if (from == to && keySize == kKey && g_on.load(std::memory_order_relaxed) && !std::memcmp(key, kZero, kKey)) return;
  g_decodeGame(from, key, to, size, keySize);
}

}  // namespace

bool Find() {
  uint8_t* get = aob::FindUnique(kGet);
  uint8_t* site = get ? aob::FindIn(get, kGetSize, kSite) : nullptr;
  if (!site) return false;
  g_get = get;
  g_seek = aob::Rel32(site + kSeek);
  g_read = aob::Rel32(site + kRead);
  g_decode = aob::Rel32(site + kDecode);
  g_seekReturn = site + kSeek + 4;
  g_readReturn = site + kRead + 4;
  return true;
}

bool Install(bool on, LogFn log, const wchar_t* gameDir) {
  if (!g_get) return false;
  g_log = log;
  g_dir = gameDir;
  const struct {
    uint8_t* at;
    void* hook;
    void** game;
  } hooks[] = {
      {g_decode, reinterpret_cast<void*>(&HkDecode), reinterpret_cast<void**>(&g_decodeGame)},
      {g_get, reinterpret_cast<void*>(&HkGet), reinterpret_cast<void**>(&g_getGame)},
      {g_seek, reinterpret_cast<void*>(&HkSeek), reinterpret_cast<void**>(&g_seekGame)},
      {g_read, reinterpret_cast<void*>(&HkRead), reinterpret_cast<void**>(&g_readGame)},
  };
  bool ok = true;
  for (const auto& h : hooks) ok = ok && MH_CreateHook(h.at, h.hook, h.game) == MH_OK;
  for (const auto& h : hooks) ok = ok && MH_EnableHook(h.at) == MH_OK;
  if (!ok) {
    for (const auto& h : hooks) MH_RemoveHook(h.at);
    return false;
  }
  g_on.store(on);
  if (g_log)
    g_log("Fixes: mapas grandes sin comprimir en exe+0x%llX: %s",
          static_cast<unsigned long long>(g_get - reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr))),
          GoodDisk() ? "se leen con 4 hilos" : "el disco no es SSD o no se sabe; los lee el juego");
  return true;
}

void Enable(bool on) { g_on.store(on); }

}  // namespace bigread
