// NoGpuWait — quita la espera a la tarjeta gráfica que Firis DX y Lydie &
// Suelle DX hacen en cada cuadro.
//
// Qué hace el juego (igual en los dos, solo cambian las direcciones):
//   Al empezar el render de cada cuadro, una función del RenderManager copia
//   dos o tres buffers de la tarjeta a otros buffers de la tarjeta, pero
//   pasando por el procesador:
//     lock(origen, leer)    -> staging nuevo + CopyResource + Map(READ):
//                              el procesador se queda esperando a que la
//                              tarjeta termine todo lo pendiente
//     lock(destino, escribir), memcpy(destino, origen, N*16 / N*32 / ...),
//     unlock de los dos     -> CopySubresourceRegion de vuelta a la tarjeta
//   Medido con PerfMeter: ~5 ms por cuadro a 1080p en Lydie (7.7 ms con
//   supersampling 200 %, peor cuadro 56 ms) y ~2 ms en Firis.
//
// Qué hace el plugin:
//   Salta ese tramo y hace las mismas copias con CopySubresourceRegion,
//   directo de buffer a buffer en la tarjeta. El resultado en el destino es el
//   mismo byte por byte, y en el mismo orden respecto a lo demás del cuadro,
//   pero el procesador ya no espera.
//   Si algo no cuadra en un cuadro (un buffer que no es de la tarjeta, un
//   tamaño fuera de rango, el plugin apagado), ese cuadro corre el código
//   original del juego tal cual.
//
// Objeto buffer de KTGL (visto en su función lock):
//   +0x10 tamaño en bytes, +0x18 ID3D11Buffer*, +0x30 staging temporal,
//   +0x40 tamaño bloqueado (0 = no bloqueado), +0x4C tipo (2 y 3 se mapean
//   directo; cualquier otro va por staging, o sea, buffer DEFAULT).
// Objeto del dispositivo (global que lee lock):
//   +0x10 ID3D11DeviceContext*, +0x30 lock (CRITICAL_SECTION en +0x10),
//   +0x2F5D byte "usar el lock".
//
// Segunda espera: subir un pedazo de un buffer.
//   Otra función (UploadRange) escribe `count` elementos de 28 bytes desde la
//   posición `start` de un buffer de la tarjeta: bloquea el buffer COMPLETO
//   para escribir (modo 2, no "descartar") -> staging nuevo + CopyResource del
//   buffer entero + Map(READ_WRITE), que espera a la tarjeta; memcpy del
//   pedazo; unlock -> CopySubresourceRegion del buffer entero de vuelta.
//   Medido con PerfMeter en Lydie, ya sin la primera espera: 2.9 ms por cuadro.
//   El plugin hace lo mismo con UpdateSubresource de solo ese pedazo: el resto
//   del buffer queda igual y no se espera a nadie. Si el buffer es DYNAMIC (el
//   caso que se vio en Lydie), el pedazo va a un buffer DEFAULT propio y de ahí
//   con CopySubresourceRegion al del juego, igual que su unlock. Se respeta el mutex que el
//   juego toma alrededor (las mismas funciones del juego).
//   Objeto buffer de esa familia: +0x10 ID3D11Buffer*, +0x18 tamaño,
//   +0x28 byte "dinámico", +0x30 tamaño bloqueado, +0x38 staging temporal.
//
// Todo se busca con patrones AOB y se valida antes de tocar nada.
#include <windows.h>
#include <d3d11.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>

#include "../Fixes/loadprofile.h"
#include "aob.h"
#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

std::atomic<bool> g_enabled{true};

// --- patrones ----------------------------------------------------------------

// Arranque del tramo de copias (justo después del "si no hay nada que hacer,
// salir"): guarda r14, decide si hay tercer par, lee N y el primer origen,
// limpia los punteros locales y llama a lock(origen 1, leer).
constexpr const char* kSitePattern =
    "4C 89 74 24 50 48 85 DB 74 0F 48 83 3D ?? ?? ?? ?? 00 74 05 41 B6 01 EB 03 45 32 F6 "
    "8B 05 ?? ?? ?? ?? 48 8D 94 24 88 00 00 00 48 8B 0D ?? ?? ?? ?? 33 FF 48 C1 E0 04 "
    "45 33 C9 45 33 C0 48 89 44 24 20 48 89 BC 24 88 00 00 00 48 89 BC 24 90 00 00 00 "
    "48 89 BC 24 98 00 00 00 48 89 7C 24 30 48 89 7C 24 38 48 89 7C 24 40 E8 ?? ?? ?? ?? 8B 05";
constexpr size_t kSiteSrc3Check = 0x0D;  // cmp qword [origen 3], 0  (disp32; 1 byte más hasta el fin)
constexpr size_t kSiteCount = 0x1E;      // mov eax, [N]
constexpr size_t kSiteSrc1 = 0x2D;       // mov rcx, [origen 1]
constexpr size_t kSiteLockCall = 0x6A;   // call lock
// Anclas más adelante en el mismo tramo.
constexpr size_t kSiteSrc2Op = 0xA2;     // 48 8B 0D: mov rcx, [origen 2]
constexpr size_t kSiteMultOp = 0xE5;     // 48 63 0D: movsxd rcx, dword [M]
constexpr size_t kSiteCount3Op = 0xF1;   // 8B 05: mov eax, [N]
constexpr size_t kSiteSrc3Op = 0x106;    // 48 8B 0D: mov rcx, [origen 3]
constexpr size_t kSiteResume = 0x1E4;    // 48 89 BC 24 80 00 00 00: lo que sigue a los unlock

// Dentro de lock: el objeto del dispositivo y sus campos.
constexpr const char* kLockDevicePattern =
    "48 8B 0D ?? ?? ?? ?? 4C 8B 91 50 30 00 00 48 8B 71 10 0F B6 A9 5D 2F 00 00";

// --- estado resuelto ---------------------------------------------------------

struct Resolved {
  void** src1 = nullptr;
  void** src2 = nullptr;
  void** src3 = nullptr;
  const uint32_t* count = nullptr;
  const int32_t* mult = nullptr;
  uint8_t** device = nullptr;
};
Resolved g_r;

uint8_t* g_site = nullptr;
void* g_trampoline = nullptr;  // el código original del tramo (MinHook)

std::atomic<uint64_t> g_applied{0};
std::atomic<uint64_t> g_fallback{0};
std::atomic<bool> g_loggedFirst{false};
std::atomic<int> g_loggedFallbacks{0};

uintptr_t Rva(const void* p) {
  return reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

template <typename T>
T Field(const void* obj, size_t off) {
  T v;
  std::memcpy(&v, static_cast<const uint8_t*>(obj) + off, sizeof v);
  return v;
}

// Un buffer de KTGL que se puede copiar en la tarjeta: tiene su ID3D11Buffer,
// va por staging (DEFAULT), no está bloqueado y le cabe `bytes`.
const char* CheckBuffer(const void* obj, uint64_t bytes, ID3D11Buffer** out) {
  if (!obj) return "objeto nulo";
  auto* buf = Field<ID3D11Buffer*>(obj, 0x18);
  if (!buf) return "sin ID3D11Buffer";
  const uint32_t kind = Field<uint32_t>(obj, 0x4C);
  if (kind == 2 || kind == 3) return "buffer que se mapea directo";
  if (Field<uint64_t>(obj, 0x40) != 0) return "buffer bloqueado";
  if (bytes > Field<uint32_t>(obj, 0x10)) return "tamaño mayor que el buffer";
  *out = buf;
  return nullptr;
}

void LogFallback(const char* why) {
  const int n = g_loggedFallbacks.fetch_add(1, std::memory_order_relaxed);
  if (n < 5) LOG("NoGpuWait: este cuadro va por el código del juego (%s)", why);
}

struct Pair {
  ID3D11Buffer* dst;
  ID3D11Buffer* src;
  uint64_t bytes;
};

// Lo llama el salto que se pone en el tramo. dst1/dst2/dst3 son rsi, rbp y
// rbx del juego en ese punto. true = copias hechas, sigue después de los
// unlock; false = el juego corre su código original.
bool DoCopies(void* dst1, void* dst2, void* dst3) {
  if (!g_enabled.load(std::memory_order_relaxed)) return false;
  Pair pairs[3] = {};
  int count = 0;
  ID3D11DeviceContext* ctx = nullptr;
  CRITICAL_SECTION* cs = nullptr;
  const char* why = nullptr;
  __try {
    const uint64_t n = *g_r.count;
    void* src1 = *g_r.src1;
    void* src2 = *g_r.src2;
    void* src3 = *g_r.src3;
    const bool third = dst3 != nullptr && src3 != nullptr;
    struct {
      void* dst;
      void* src;
      uint64_t bytes;
    } want[3] = {{dst1, src1, n * 16}, {dst2, src2, n * 32}, {dst3, src3, 0}};
    if (third) want[2].bytes = static_cast<uint64_t>(static_cast<int64_t>(*g_r.mult)) * n;
    const int total = third ? 3 : 2;
    for (int i = 0; i < total && !why; ++i) {
      if (want[i].bytes == 0) continue;  // el juego bloquea y copia 0 bytes: nada que hacer
      if (want[i].bytes > 0xFFFFFFFFull) {
        why = "tamaño fuera de rango";
        break;
      }
      Pair p{};
      why = CheckBuffer(want[i].dst, want[i].bytes, &p.dst);
      if (!why) why = CheckBuffer(want[i].src, want[i].bytes, &p.src);
      if (!why && p.dst == p.src) why = "origen y destino iguales";
      p.bytes = want[i].bytes;
      if (!why) pairs[count++] = p;
    }
    if (!why) {
      const uint8_t* dev = *g_r.device;
      if (!dev) why = "sin dispositivo";
      if (!why) {
        ctx = Field<ID3D11DeviceContext*>(dev, 0x10);
        if (!ctx) why = "sin contexto";
        if (Field<uint8_t>(dev, 0x2F5D)) {
          const uint8_t* lock = Field<const uint8_t*>(dev, 0x30);
          if (lock) cs = reinterpret_cast<CRITICAL_SECTION*>(const_cast<uint8_t*>(lock) + 0x10);
        }
      }
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    why = "excepción al leer los buffers";
  }
  if (why) {
    g_fallback.fetch_add(1, std::memory_order_relaxed);
    LogFallback(why);
    return false;
  }

  if (cs) EnterCriticalSection(cs);
  for (int i = 0; i < count; ++i) {
    const D3D11_BOX box{0, 0, 0, static_cast<UINT>(pairs[i].bytes), 1, 1};
    ctx->CopySubresourceRegion(pairs[i].dst, 0, 0, 0, 0, pairs[i].src, 0, &box);
  }
  if (cs) LeaveCriticalSection(cs);

  g_applied.fetch_add(1, std::memory_order_relaxed);
  if (!g_loggedFirst.exchange(true, std::memory_order_relaxed)) {
    LOG("NoGpuWait: primera copia directa en la tarjeta (%d buffers: %llu, %llu, %llu bytes)", count,
        static_cast<unsigned long long>(count > 0 ? pairs[0].bytes : 0),
        static_cast<unsigned long long>(count > 1 ? pairs[1].bytes : 0),
        static_cast<unsigned long long>(count > 2 ? pairs[2].bytes : 0));
  }
  return true;
}

// --- el salto ----------------------------------------------------------------
//
// En el sitio (mov [rsp+50h], r14) MinHook pone un jmp a este código:
//   mov rcx, rsi / mov rdx, rbp / mov r8, rbx
//   mov rax, DoCopies / call rax           ; la pila está alineada a 16 ahí
//   test al, al / je original
//   xor edi, edi                           ; lo que el juego deja en edi
//   jmp [sitio + 0x1E4]                    ; después de los unlock
// original:
//   jmp [trampolín]                        ; mov [rsp+50h], r14 y de vuelta
// r14 no se toca: el juego lo guarda y lo restaura dentro del tramo saltado.
uint8_t* BuildStub(void* resume) {
  auto* stub = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
  if (!stub) return nullptr;
  uint8_t* p = stub;
  auto put = [&p](std::initializer_list<uint8_t> b) {
    for (uint8_t c : b) *p++ = c;
  };
  auto put64 = [&p](const void* v) {
    std::memcpy(p, &v, 8);
    p += 8;
  };
  put({0x48, 0x89, 0xF1});  // mov rcx, rsi
  put({0x48, 0x89, 0xEA});  // mov rdx, rbp
  put({0x49, 0x89, 0xD8});  // mov r8, rbx
  put({0x48, 0xB8});        // mov rax, imm64
  put64(reinterpret_cast<const void*>(&DoCopies));
  put({0xFF, 0xD0});  // call rax
  put({0x84, 0xC0});  // test al, al
  put({0x74, 0x10});  // je +16 (original)
  put({0x31, 0xFF});  // xor edi, edi
  put({0xFF, 0x25, 0, 0, 0, 0});  // jmp [rip+0]
  put64(resume);
  // original:
  put({0xFF, 0x25, 0, 0, 0, 0});  // jmp [rip+0]
  put64(nullptr);  // se llena cuando MinHook da el trampolín (kStubTrampolineSlot)
  return stub;
}

// Bytes antes del slot del trampolín: 3 movs (9), mov rax (10), call/test/je/xor (8),
// jmp [rip] + destino (14), jmp [rip] (6).
constexpr size_t kStubTrampolineSlot = 9 + 10 + 8 + 14 + 6;

bool Install() {
  size_t hits = 0;
  uint8_t* site = aob::FindUnique(kSitePattern, &hits);
  if (!site) {
    LOG("NoGpuWait: no se encontró la copia de buffers (%zu coincidencias), no se hace nada", hits);
    return false;
  }
  auto bytesAt = [site](size_t off, std::initializer_list<uint8_t> b) {
    size_t i = 0;
    for (uint8_t c : b)
      if (site[off + i++] != c) return false;
    return true;
  };
  if (!bytesAt(kSiteSrc2Op, {0x48, 0x8B, 0x0D}) || !bytesAt(kSiteMultOp, {0x48, 0x63, 0x0D}) ||
      !bytesAt(kSiteCount3Op, {0x8B, 0x05}) || !bytesAt(kSiteSrc3Op, {0x48, 0x8B, 0x0D}) ||
      !bytesAt(kSiteResume, {0x48, 0x89, 0xBC, 0x24, 0x80, 0x00, 0x00, 0x00})) {
    LOG("NoGpuWait: la copia de buffers no tiene la forma esperada, no se hace nada");
    return false;
  }
  uint8_t* src3Check = aob::Rel32(site + kSiteSrc3Check, 1);
  uint8_t* src3 = aob::Rel32(site + kSiteSrc3Op + 3);
  uint8_t* count = aob::Rel32(site + kSiteCount);
  uint8_t* count3 = aob::Rel32(site + kSiteCount3Op + 2);
  if (src3Check != src3 || count != count3) {
    LOG("NoGpuWait: los globales del tramo no coinciden entre sí, no se hace nada");
    return false;
  }
  uint8_t* lock = aob::Rel32(site + kSiteLockCall);
  uint8_t* devAt = aob::FindIn(lock, 0x100, kLockDevicePattern);
  if (!devAt) {
    LOG("NoGpuWait: la función lock no tiene la forma esperada, no se hace nada");
    return false;
  }
  g_r.src1 = reinterpret_cast<void**>(aob::Rel32(site + kSiteSrc1));
  g_r.src2 = reinterpret_cast<void**>(aob::Rel32(site + kSiteSrc2Op + 3));
  g_r.src3 = reinterpret_cast<void**>(src3);
  g_r.count = reinterpret_cast<const uint32_t*>(count);
  g_r.mult = reinterpret_cast<const int32_t*>(aob::Rel32(site + kSiteMultOp + 3));
  g_r.device = reinterpret_cast<uint8_t**>(aob::Rel32(devAt + 3));

  uint8_t* stub = BuildStub(site + kSiteResume);
  if (!stub) {
    LOG("NoGpuWait: no hay memoria para el salto (error %lu), no se hace nada", GetLastError());
    return false;
  }
  const MH_STATUS init = MH_Initialize();
  if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoGpuWait: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(init));
    VirtualFree(stub, 0, MEM_RELEASE);
    return false;
  }
  // MinHook pide que el destino ya sea ejecutable: el stub nace RWX y queda
  // en solo lectura y ejecución en cuanto se llena el trampolín.
  MH_STATUS st = MH_CreateHook(site, stub, &g_trampoline);
  if (st == MH_OK) {
    std::memcpy(stub + kStubTrampolineSlot, &g_trampoline, 8);
    DWORD old = 0;
    if (!VirtualProtect(stub, 4096, PAGE_EXECUTE_READ, &old)) st = MH_ERROR_MEMORY_PROTECT;
    FlushInstructionCache(GetCurrentProcess(), stub, 4096);
  }
  if (st == MH_OK) st = MH_EnableHook(site);
  if (st != MH_OK) {
    LOG("NoGpuWait: no se pudo enganchar (%s), no se hace nada", MH_StatusToString(st));
    MH_RemoveHook(site);
    VirtualFree(stub, 0, MEM_RELEASE);
    return false;
  }
  g_site = site;
  LOG("NoGpuWait: listo en exe+0x%llX (lock exe+0x%llX), Enabled=%d",
      static_cast<unsigned long long>(Rva(site)), static_cast<unsigned long long>(Rva(lock)),
      g_enabled.load() ? 1 : 0);
  return true;
}

// --- segunda espera: UploadRange ----------------------------------------------

// void UploadRange(Range* r): r = {uint32 start, uint32 count, Buffer* buf, const void* data}
constexpr const char* kUploadPattern =
    "48 89 5C 24 10 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 33 DB 48 8B F9 48 85 C0 74 11 48 8D 58 50 "
    "48 85 DB 74 08 48 8B CB E8 ?? ?? ?? ?? 48 C7 44 24 30 00 00 00 00 66 66 66 0F 1F 84 00 00 00 00 00 "
    "48 8B 4F 08 48 8D 54 24 30 41 B8 02 00 00 00 E8 ?? ?? ?? ?? 48 8B 54 24 30 48 85 D2 75 13 "
    "8D 4A 01 FF 15 ?? ?? ?? ?? 48 8B 54 24 30 48 85 D2 74 CF 8B 47 04 4C 6B C0 1C 8B 07 48 6B C8 1C "
    "48 03 CA 48 8B 57 10 E8 ?? ?? ?? ?? 48 8B 4F 08 E8 ?? ?? ?? ?? 48 85 DB 74 08 48 8B CB E8";
constexpr size_t kUploadMutexGlobal = 13;  // mov rax, [global del mutex]
constexpr size_t kUploadMutexEnter = 40;   // call entrar
constexpr size_t kUploadLock = 80;         // call lock(buf, &p, 2)
constexpr size_t kUploadMutexLeave = 156;  // call salir
constexpr uint32_t kUploadStride = 0x1C;
// lock(buf, &p, modo) = { rax = [buf+18h]; r9 = 0; call lock2 }
constexpr const char* kUploadLockPattern = "48 83 EC 38 48 8B 41 18 45 33 C9 48 89 44 24 20 E8";
// Dentro de lock2: el objeto del dispositivo.
constexpr const char* kUploadDevicePattern =
    "4C 8B 35 ?? ?? ?? ?? 4C 89 BC 24 90 00 00 00 49 8B 76 10 45 0F B6 BE 5D 2F 00 00";

struct UploadRange {
  uint32_t start;
  uint32_t count;
  void* buf;
  const void* data;
};
using Upload_t = void (*)(UploadRange*);
using MutexFn_t = void (*)(void*);
Upload_t g_origUpload = nullptr;
void** g_uploadMutexGlobal = nullptr;
MutexFn_t g_mutexEnter = nullptr;
MutexFn_t g_mutexLeave = nullptr;
uint8_t** g_uploadDevice = nullptr;
std::atomic<uint64_t> g_uploadApplied{0};
std::atomic<bool> g_uploadLoggedFirst{false};
std::atomic<int> g_uploadLoggedFallbacks{0};
// Para buffers DYNAMIC (no aceptan UpdateSubresource): un buffer DEFAULT
// propio donde se escribe el pedazo y de ahí se copia en la tarjeta, como hace
// el unlock del juego con su staging. Solo se usa dentro del mutex del juego.
ID3D11Buffer* g_scratch = nullptr;
UINT g_scratchSize = 0;

bool EnsureScratch(ID3D11DeviceContext* ctx, UINT bytes) {
  if (g_scratch && g_scratchSize >= bytes) return true;
  ID3D11Device* dev = nullptr;
  ctx->GetDevice(&dev);
  if (!dev) return false;
  UINT size = 4096;
  while (size < bytes) size *= 2;
  const D3D11_BUFFER_DESC bd{size, D3D11_USAGE_DEFAULT, 0, 0, 0, 0};
  ID3D11Buffer* fresh = nullptr;
  const HRESULT hr = dev->CreateBuffer(&bd, nullptr, &fresh);
  dev->Release();
  if (FAILED(hr) || !fresh) {
    LOG("NoGpuWait: no se pudo crear el buffer auxiliar de %u bytes (0x%08lX)", size, static_cast<unsigned long>(hr));
    return false;
  }
  if (g_scratch) g_scratch->Release();
  g_scratch = fresh;
  g_scratchSize = size;
  return true;
}

void HookUpload(UploadRange* r) {
  if (!g_enabled.load(std::memory_order_relaxed)) return g_origUpload(r);
  ID3D11Buffer* buf = nullptr;
  ID3D11DeviceContext* ctx = nullptr;
  CRITICAL_SECTION* cs = nullptr;
  D3D11_BOX box{};
  bool dynamicBuf = false;
  const char* why = nullptr;
  __try {
    const uint64_t begin = uint64_t(r->start) * kUploadStride;
    const uint64_t end = begin + uint64_t(r->count) * kUploadStride;
    const uint8_t* obj = static_cast<const uint8_t*>(r->buf);
    if (r->count == 0) why = "nada que subir";
    else if (!obj) why = "objeto nulo";
    else if (!r->data) why = "sin datos";
    if (!why) {
      buf = Field<ID3D11Buffer*>(obj, 0x10);
      if (!buf) why = "sin ID3D11Buffer";
      else if (Field<uint32_t>(obj, 0x30) != 0 || Field<void*>(obj, 0x38) != nullptr) why = "buffer bloqueado";
      else if (end > Field<uint64_t>(obj, 0x18) || end > 0xFFFFFFFFull) why = "pedazo fuera del buffer";
    }
    if (!why) {
      D3D11_BUFFER_DESC desc{};
      buf->GetDesc(&desc);
      dynamicBuf = desc.Usage == D3D11_USAGE_DYNAMIC;
      if (desc.Usage != D3D11_USAGE_DEFAULT && !dynamicBuf) why = "buffer que no es DEFAULT ni DYNAMIC";
      else if ((Field<uint8_t>(obj, 0x28) != 0) != dynamicBuf) why = "el tipo del buffer no cuadra";
      else if (end > desc.ByteWidth) why = "pedazo fuera del buffer";
    }
    if (!why) {
      const uint8_t* dev = *g_uploadDevice;
      ctx = dev ? Field<ID3D11DeviceContext*>(dev, 0x10) : nullptr;
      if (!ctx) why = "sin contexto";
      else if (Field<uint8_t>(dev, 0x2F5D)) {
        const uint8_t* lock = Field<const uint8_t*>(dev, 0x30);
        if (lock) cs = reinterpret_cast<CRITICAL_SECTION*>(const_cast<uint8_t*>(lock) + 0x10);
      }
    }
    box = D3D11_BOX{static_cast<UINT>(begin), 0, 0, static_cast<UINT>(end), 1, 1};
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    why = "excepción al leer el buffer";
  }
  if (why) {
    if (g_uploadLoggedFallbacks.fetch_add(1, std::memory_order_relaxed) < 5)
      LOG("NoGpuWait: esta subida va por el código del juego (%s)", why);
    return g_origUpload(r);
  }

  // Igual que el juego: su mutex alrededor de todo.
  void* const mutexHolder = *g_uploadMutexGlobal;
  void* const mutex = mutexHolder ? static_cast<uint8_t*>(mutexHolder) + 0x50 : nullptr;
  if (mutex) g_mutexEnter(mutex);
  if (cs) EnterCriticalSection(cs);
  bool done = true;
  if (!dynamicBuf) {
    ctx->UpdateSubresource(buf, 0, &box, r->data, 0, 0);
  } else if (EnsureScratch(ctx, box.right - box.left)) {
    const D3D11_BOX piece{0, 0, 0, box.right - box.left, 1, 1};
    ctx->UpdateSubresource(g_scratch, 0, &piece, r->data, 0, 0);
    ctx->CopySubresourceRegion(buf, 0, box.left, 0, 0, g_scratch, 0, &piece);
  } else {
    done = false;
  }
  if (cs) LeaveCriticalSection(cs);
  if (mutex) g_mutexLeave(mutex);
  if (!done) return g_origUpload(r);

  g_uploadApplied.fetch_add(1, std::memory_order_relaxed);
  if (!g_uploadLoggedFirst.exchange(true, std::memory_order_relaxed))
    LOG("NoGpuWait: primera subida directa (bytes %u a %u de un buffer %s)", box.left, box.right,
        dynamicBuf ? "DYNAMIC, por el buffer auxiliar" : "DEFAULT");
}

bool InstallUpload() {
  size_t hits = 0;
  uint8_t* fn = aob::FindUnique(kUploadPattern, &hits);
  if (!fn) {
    LOG("NoGpuWait: no se encontró la subida de pedazos (%zu coincidencias), esa parte no se aplica", hits);
    return false;
  }
  uint8_t* lock = aob::Rel32(fn + kUploadLock);
  if (aob::FindIn(lock, 0x20, kUploadLockPattern) != lock) {
    LOG("NoGpuWait: el lock de la subida no tiene la forma esperada, esa parte no se aplica");
    return false;
  }
  uint8_t* lock2 = aob::Rel32(lock + 0x11);
  uint8_t* devAt = aob::FindIn(lock2, 0x100, kUploadDevicePattern);
  if (!devAt) {
    LOG("NoGpuWait: el lock de la subida no tiene la forma esperada, esa parte no se aplica");
    return false;
  }
  g_uploadMutexGlobal = reinterpret_cast<void**>(aob::Rel32(fn + kUploadMutexGlobal));
  g_mutexEnter = reinterpret_cast<MutexFn_t>(aob::Rel32(fn + kUploadMutexEnter));
  g_mutexLeave = reinterpret_cast<MutexFn_t>(aob::Rel32(fn + kUploadMutexLeave));
  g_uploadDevice = reinterpret_cast<uint8_t**>(aob::Rel32(devAt + 3));

  const MH_STATUS init = MH_Initialize();
  if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("NoGpuWait: MH_Initialize falló (%s), esa parte no se aplica", MH_StatusToString(init));
    return false;
  }
  MH_STATUS st = MH_CreateHook(fn, reinterpret_cast<void*>(&HookUpload), reinterpret_cast<void**>(&g_origUpload));
  if (st == MH_OK) st = MH_EnableHook(fn);
  if (st != MH_OK) {
    LOG("NoGpuWait: no se pudo enganchar la subida (%s), esa parte no se aplica", MH_StatusToString(st));
    MH_RemoveHook(fn);
    return false;
  }
  LOG("NoGpuWait: subida de pedazos lista en exe+0x%llX (lock exe+0x%llX)", static_cast<unsigned long long>(Rva(fn)),
      static_cast<unsigned long long>(Rva(lock)));
  return true;
}

void OnEnabled(int32_t value, void*) {
  g_enabled.store(value != 0, std::memory_order_relaxed);
  LOG("NoGpuWait: Enabled=%d (hasta ahora %llu cuadros con copia directa, %llu por el código del juego, "
      "%llu subidas directas)",
      value != 0 ? 1 : 0, static_cast<unsigned long long>(g_applied.load()),
      static_cast<unsigned long long>(g_fallback.load()), static_cast<unsigned long long>(g_uploadApplied.load()));
}

// ---------------------------------------------------------------------------
// Cargas: std::this_thread::sleep_until del juego (la misma función en los
// tres juegos).
//   Al cargar una zona, el hilo principal pide cada recurso y espera a que el
//   hilo de carga lo termine con un ciclo: revisa el estado y, si no está,
//   duerme 10 microsegundos. En PC, sleep_until redondea a 1 ms y llama
//   Sleep(1), que tarda ~1.4 ms con el reloj fino (13 ms sin él). Medido en
//   Lydie: unas 600 de esas esperas por carga, ~850 ms de la congelada de ~1 s.
//   FastPoll: cuando el juego pide dormir menos de 0.1 ms, en vez de dormir
//   1 ms cede el procesador (SwitchToThread) y regresa, que es lo que el
//   juego quería. El ciclo del juego vuelve a revisar el estado solo.
// Diagnóstico (solo con [Diagnostics] Enabled=1): cada segundo en que alguien
// durmió más de 200 ms en total, escribe en el log quién durmió, cuántas
// veces, cuánto pedía y desde dónde.
// ---------------------------------------------------------------------------
constexpr char kSleepUntilPattern[] =
    "40 53 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 30 48 8B D9 BA 01 00 00 00 "
    "48 8D 4C 24 20 E8 ?? ?? ?? ?? 48 8D 54 24 20 48 8B CB E8 ?? ?? ?? ?? 8B C8 FF 15";
constexpr int kDiagFrames = 6;
struct SleepStat {
  DWORD tid;
  int kind;  // 0 = sleep_until del juego, 1 = Sleep de Windows
  uintptr_t frames[kDiagFrames];
  uint32_t calls;
  double ms;
  double maxReqMs;
};
using SleepUntil_t = void (*)(const void*);
SleepUntil_t g_origSleepUntil = nullptr;
SRWLOCK g_statLock = SRWLOCK_INIT;
SleepStat g_stats[160];
int g_statCount = 0;
uint32_t g_statDropped = 0;
double g_qpfMs = 0;
std::atomic<bool> g_fastPoll{true};
bool g_sleepDiag = false;
std::atomic<uint64_t> g_fastPolls{0};

void RecordSleep(int kind, void* const* bt, double reqMs, double ms);

// Sleep de Windows (solo diagnóstico): para ver quién más duerme durante una
// carga, por ejemplo el hilo de la pantalla "Now Loading".
using Sleep_t = void(WINAPI*)(DWORD);
Sleep_t g_origSleep = nullptr;
uintptr_t g_sleepUntilInnerRet = 0;  // la llamada a Sleep de sleep_until ya se cuenta aparte

void WINAPI HkSleep(DWORD msReq) {
  void* bt[kDiagFrames] = {};
  RtlCaptureStackBackTrace(1, kDiagFrames, bt, nullptr);
  if (reinterpret_cast<uintptr_t>(bt[0]) == g_sleepUntilInnerRet || !g_qpfMs) {
    g_origSleep(msReq);
    return;
  }
  LARGE_INTEGER a, b;
  QueryPerformanceCounter(&a);
  g_origSleep(msReq);
  QueryPerformanceCounter(&b);
  RecordSleep(1, bt, static_cast<double>(msReq), static_cast<double>(b.QuadPart - a.QuadPart) / g_qpfMs);
}

void HkSleepUntil(const void* xt) {
  // xtime: segundos (int64) y nanosegundos (int32) desde 1970, en tiempo absoluto.
  FILETIME ft;
  GetSystemTimePreciseAsFileTime(&ft);
  const int64_t now100 = static_cast<int64_t>((static_cast<uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) -
                         116444736000000000LL;
  const int64_t sec = *static_cast<const int64_t*>(xt);
  const int32_t nsec = *reinterpret_cast<const int32_t*>(static_cast<const uint8_t*>(xt) + 8);
  const double reqMs = static_cast<double>(sec * 1000000000LL + nsec - now100 * 100) / 1e6;
  const bool fast = reqMs < 0.1 && g_fastPoll.load(std::memory_order_relaxed);
  if (fast) {
    g_fastPolls.fetch_add(1, std::memory_order_relaxed);
    if (!g_sleepDiag) {
      SwitchToThread();
      return;
    }
  } else if (!g_sleepDiag) {
    g_origSleepUntil(xt);
    return;
  }
  void* bt[kDiagFrames] = {};
  RtlCaptureStackBackTrace(1, kDiagFrames, bt, nullptr);
  LARGE_INTEGER a, b;
  QueryPerformanceCounter(&a);
  if (fast)
    SwitchToThread();
  else
    g_origSleepUntil(xt);
  QueryPerformanceCounter(&b);
  const double ms = static_cast<double>(b.QuadPart - a.QuadPart) / g_qpfMs;

  RecordSleep(0, bt, reqMs, ms);
}

void RecordSleep(int kind, void* const* bt, double reqMs, double ms) {
  const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  uintptr_t fr[kDiagFrames];
  for (int i = 0; i < kDiagFrames; ++i) {
    const uintptr_t v = reinterpret_cast<uintptr_t>(bt[i]);
    fr[i] = (v > base && v - base < 0x4000000) ? v - base : 0;
  }
  if (kind) {  // Sleep de Windows: solo si lo pidió el juego
    bool fromExe = false;
    for (uintptr_t f : fr) fromExe |= f != 0;
    if (!fromExe) return;
  }
  const DWORD tid = GetCurrentThreadId();
  AcquireSRWLockExclusive(&g_statLock);
  SleepStat* st = nullptr;
  for (int i = 0; i < g_statCount && !st; ++i)
    if (g_stats[i].tid == tid && g_stats[i].kind == kind && std::memcmp(g_stats[i].frames, fr, sizeof fr) == 0) st = &g_stats[i];
  if (!st && g_statCount < static_cast<int>(std::size(g_stats))) {
    st = &g_stats[g_statCount++];
    *st = SleepStat{};
    st->tid = tid;
    st->kind = kind;
    std::memcpy(st->frames, fr, sizeof fr);
  }
  if (st) {
    ++st->calls;
    st->ms += ms;
    if (reqMs > st->maxReqMs) st->maxReqMs = reqMs;
  } else {
    ++g_statDropped;
  }
  ReleaseSRWLockExclusive(&g_statLock);
}

DWORD WINAPI SleepDiagThread(void*) {
  static SleepStat snap[std::size(g_stats)];
  for (;;) {
    (g_origSleep ? g_origSleep : ::Sleep)(1000);
    AcquireSRWLockExclusive(&g_statLock);
    const int n = g_statCount;
    std::memcpy(snap, g_stats, sizeof(SleepStat) * n);
    const uint32_t dropped = g_statDropped;
    g_statCount = 0;
    g_statDropped = 0;
    ReleaseSRWLockExclusive(&g_statLock);
    double total = 0;
    uint64_t calls = 0;
    for (int i = 0; i < n; ++i) {
      if (snap[i].kind) continue;
      total += snap[i].ms;
      calls += snap[i].calls;
    }
    // Solo los segundos con carga: mucho tiempo en sleep_until, o muchas
    // vueltas (con FastPoll cada una dura microsegundos).
    if (total < 200.0 && calls < 50000) continue;
    std::sort(snap, snap + n, [](const SleepStat& x, const SleepStat& y) {
      return x.kind != y.kind ? x.kind > y.kind : x.kind ? x.ms > y.ms : x.calls > y.calls;
    });
    LOG("NoGpuWait[diag]: en el último segundo el juego esperó %llu veces, %.0f ms, en sleep_until (%d sitios, %u "
        "sin anotar)",
        static_cast<unsigned long long>(calls), total, n, dropped);
    for (int i = 0, shown = 0; i < n && shown < 14; ++i) {
      if (snap[i].kind && snap[i].ms < 5.0) continue;
      ++shown;
      const SleepStat& t = snap[i];
      char where[200];
      int w = 0;
      for (int k = 0; k < kDiagFrames && w < 180; ++k)
        w += std::snprintf(where + w, sizeof where - w, t.frames[k] ? "%s0x%llX" : "%s?", k ? " < " : "",
                           static_cast<unsigned long long>(t.frames[k]));
      LOG("NoGpuWait[diag]:   hilo %lu, %s: %u veces, %.0f ms (pedía hasta %.2f ms) desde exe+%s", t.tid,
          t.kind ? "Sleep" : "sleep_until", t.calls, t.ms, t.maxReqMs, where);
    }
  }
}

bool InstallSleepHook(bool diag) {
  g_sleepDiag = diag;
  uint8_t* fn = aob::FindUnique(kSleepUntilPattern);
  if (!fn) {
    LOG("NoGpuWait: no encontré sleep_until, las cargas se quedan como están");
    return false;
  }
  LARGE_INTEGER f;
  QueryPerformanceFrequency(&f);
  g_qpfMs = static_cast<double>(f.QuadPart) / 1000.0;
  const MH_STATUS init = MH_Initialize();
  if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) return false;
  MH_STATUS st = MH_CreateHook(fn, reinterpret_cast<void*>(&HkSleepUntil), reinterpret_cast<void**>(&g_origSleepUntil));
  if (st == MH_OK) st = MH_EnableHook(fn);
  if (st != MH_OK) {
    LOG("NoGpuWait: no se pudo enganchar sleep_until (%s)", MH_StatusToString(st));
    return false;
  }
  if (diag) {
    g_sleepUntilInnerRet = reinterpret_cast<uintptr_t>(fn) + 0x3C;  // después de su call [Sleep]
    void* sleepFn = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "Sleep"));
    MH_STATUS ss = sleepFn ? MH_CreateHook(sleepFn, reinterpret_cast<void*>(&HkSleep),
                                           reinterpret_cast<void**>(&g_origSleep))
                           : MH_ERROR_FUNCTION_NOT_FOUND;
    if (ss == MH_OK) ss = MH_EnableHook(sleepFn);
    if (ss != MH_OK) LOG("NoGpuWait[diag]: no se pudo enganchar Sleep (%s)", MH_StatusToString(ss));
  }
  if (diag)
    if (HANDLE h = CreateThread(nullptr, 0, &SleepDiagThread, nullptr, 0, nullptr)) CloseHandle(h);
  LOG("NoGpuWait: sleep_until enganchado en exe+0x%llX (FastPoll=%d%s)", static_cast<unsigned long long>(Rva(fn)),
      g_fastPoll.load() ? 1 : 0, diag ? ", con diagnóstico" : "");
  return true;
}

void OnFastPoll(int32_t value, void*) {
  g_fastPoll.store(value != 0, std::memory_order_relaxed);
  LOG("NoGpuWait: FastPoll=%d (hasta ahora %llu esperas cortas sin dormir)", value != 0 ? 1 : 0,
      static_cast<unsigned long long>(g_fastPolls.load()));
}

// ---------------------------------------------------------------------------
// Diagnóstico de cargas, parte 2 (solo con [Diagnostics] Enabled=1). No cambia
// nada: engancha la función del juego que espera a que un trabajo termine
// (exe+0x6F4B30 en Lydie; la misma en los tres juegos). Por cada espera anota
// cuánto duró, la cola del trabajo ([trabajo+0x10]), su estado al empezar
// ([trabajo+4]) y desde dónde se esperó. Cada segundo con 100 ms o más de
// espera, escribe en el log las que más tiempo se llevaron.
// ---------------------------------------------------------------------------
constexpr char kWaitJobPattern[] =
    "48 89 5C 24 18 55 56 57 48 83 EC 40 33 F6 48 8B D9 48 BD B3 94 D6 26 E8 0B 2E 11 8D 7E 4A";
constexpr int kJobFrames = 8;
struct JobWaitStat {
  DWORD tid;
  int queue;
  int state;
  uintptr_t frames[kJobFrames];
  uint32_t count;
  double ms;
  double maxMs;
};
using WaitJob_t = uint64_t (*)(void*);  // por si alguien usa lo que queda en rax
WaitJob_t g_origWaitJob = nullptr;
SRWLOCK g_jobLock = SRWLOCK_INIT;
JobWaitStat g_jobStats[128];
int g_jobCount = 0;
uint32_t g_jobDropped = 0;

uint64_t HkWaitJob(void* job) {
  const uint8_t* j = static_cast<const uint8_t*>(job);
  const int state = j ? *reinterpret_cast<const volatile int*>(j + 4) : -1;
  const int queue = j ? *reinterpret_cast<const int*>(j + 0x10) : -1;
  void* bt[kJobFrames] = {};
  RtlCaptureStackBackTrace(1, kJobFrames, bt, nullptr);
  LARGE_INTEGER a, b;
  QueryPerformanceCounter(&a);
  loadprofile::g_waiter.store(GetCurrentThreadId(), std::memory_order_relaxed);
  const uint64_t ret = g_origWaitJob(job);
  loadprofile::g_waiter.store(0, std::memory_order_relaxed);
  QueryPerformanceCounter(&b);
  const double ms = static_cast<double>(b.QuadPart - a.QuadPart) / g_qpfMs;

  const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  uintptr_t fr[kJobFrames];
  for (int i = 0; i < kJobFrames; ++i) {
    const uintptr_t v = reinterpret_cast<uintptr_t>(bt[i]);
    fr[i] = (v > base && v - base < 0x4000000) ? v - base : 0;
  }
  const DWORD tid = GetCurrentThreadId();
  AcquireSRWLockExclusive(&g_jobLock);
  JobWaitStat* st = nullptr;
  for (int i = 0; i < g_jobCount && !st; ++i) {
    JobWaitStat& e = g_jobStats[i];
    if (e.tid == tid && e.queue == queue && e.state == state && std::memcmp(e.frames, fr, sizeof fr) == 0) st = &e;
  }
  if (!st && g_jobCount < static_cast<int>(std::size(g_jobStats))) {
    st = &g_jobStats[g_jobCount++];
    *st = JobWaitStat{};
    st->tid = tid;
    st->queue = queue;
    st->state = state;
    std::memcpy(st->frames, fr, sizeof fr);
  }
  if (st) {
    ++st->count;
    st->ms += ms;
    if (ms > st->maxMs) st->maxMs = ms;
  } else {
    ++g_jobDropped;
  }
  ReleaseSRWLockExclusive(&g_jobLock);
  return ret;
}

DWORD WINAPI JobDiagThread(void*) {
  static JobWaitStat snap[std::size(g_jobStats)];
  for (;;) {
    (g_origSleep ? g_origSleep : ::Sleep)(1000);
    AcquireSRWLockExclusive(&g_jobLock);
    const int n = g_jobCount;
    std::memcpy(snap, g_jobStats, sizeof(JobWaitStat) * n);
    const uint32_t dropped = g_jobDropped;
    g_jobCount = 0;
    g_jobDropped = 0;
    ReleaseSRWLockExclusive(&g_jobLock);
    double total = 0;
    uint64_t count = 0;
    for (int i = 0; i < n; ++i) {
      total += snap[i].ms;
      count += snap[i].count;
    }
    if (total < 100.0) continue;
    std::sort(snap, snap + n, [](const JobWaitStat& x, const JobWaitStat& y) { return x.ms > y.ms; });
    LOG("NoGpuWait[trabajos]: en el último segundo se esperaron %llu trabajos, %.0f ms en total (%d sitios, %u sin "
        "anotar)",
        static_cast<unsigned long long>(count), total, n, dropped);
    for (int i = 0; i < n && i < 10; ++i) {
      const JobWaitStat& t = snap[i];
      if (t.ms < 5.0) break;
      char where[260];
      int w = 0;
      for (int k = 0; k < kJobFrames && w < 240; ++k)
        w += std::snprintf(where + w, sizeof where - w, t.frames[k] ? "%s0x%llX" : "%s?", k ? " < " : "",
                           static_cast<unsigned long long>(t.frames[k]));
      LOG("NoGpuWait[trabajos]:   hilo %lu, cola %d, estado %d: %u esperas, %.0f ms (la más larga %.1f ms) desde exe+%s",
          t.tid, t.queue, t.state, t.count, t.ms, t.maxMs, where);
    }
  }
}

void InstallJobDiag() {
  uint8_t* fn = aob::FindUnique(kWaitJobPattern);
  if (!fn) {
    LOG("NoGpuWait[trabajos]: no encontré la espera de trabajos");
    return;
  }
  if (!g_qpfMs) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpfMs = static_cast<double>(f.QuadPart) / 1000.0;
  }
  const MH_STATUS init = MH_Initialize();
  if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) return;
  MH_STATUS st = MH_CreateHook(fn, reinterpret_cast<void*>(&HkWaitJob), reinterpret_cast<void**>(&g_origWaitJob));
  if (st == MH_OK) st = MH_EnableHook(fn);
  if (st != MH_OK) {
    LOG("NoGpuWait[trabajos]: no se pudo enganchar (%s)", MH_StatusToString(st));
    return;
  }
  if (HANDLE h = CreateThread(nullptr, 0, &JobDiagThread, nullptr, 0, nullptr)) CloseHandle(h);
  LOG("NoGpuWait[trabajos]: midiendo esperas de trabajos en exe+0x%llX", static_cast<unsigned long long>(Rva(fn)));
}

bool InLoader(const BarrelAPI* api, const void* fn) {
  HMODULE fnMod = nullptr, logMod = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  if (!fn || !GetModuleHandleExW(kFlags, static_cast<LPCWSTR>(fn), &fnMod)) return false;
  if (!GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(api->Log), &logMod)) return false;
  return fnMod == logMod;
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  if (BarrelHasPluginDescription(api) && InLoader(api, reinterpret_cast<const void*>(api->SetPluginDescription)))
    api->SetPluginDescription("NoGpuWait",
                              "Stops the game from waiting for the graphics card at the start of every frame: "
                              "buffers it copied through the CPU are copied on the GPU instead.");
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  const bool enabled = GetPrivateProfileIntW(L"NoGpuWait", L"Enabled", 1, ini.c_str()) != 0;
  g_enabled.store(enabled);

  // Se engancha aunque esté apagado, para poder prenderlo desde el menú y
  // comparar sin reiniciar.
  // Las cargas no dependen de los patrones del render: van primero.
  const bool fastPoll = GetPrivateProfileIntW(L"NoGpuWait", L"FastPoll", 1, ini.c_str()) != 0;
  g_fastPoll.store(fastPoll);
  if (api->diagnostics) InstallJobDiag();
  if (InstallSleepHook(api->diagnostics) && BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = "NoGpuWait";
    o.section = L"NoGpuWait";
    o.key = L"FastPoll";
    o.label = "Faster area loading";
    o.help = "While loading, the game checks its loading threads every 10 microseconds, but on PC each check "
             "sleeps over 1 ms. This makes the check as short as the game asked.";
    o.value = fastPoll ? 1 : 0;
    o.onChange = &OnFastPoll;
    api->AddOption(&o);
  }
  const bool copies = Install();
  const bool uploads = InstallUpload();
  if (!copies && !uploads) return;

  if (BarrelHasOptions(api)) {
    BarrelOption o{};
    o.size = sizeof o;
    o.type = BARREL_OPTION_BOOL;
    o.plugin = "NoGpuWait";
    o.section = L"NoGpuWait";
    o.key = L"Enabled";
    o.label = "Skip GPU wait";
    o.help = "Copy the per-frame buffers on the graphics card instead of waiting for it.";
    o.value = enabled ? 1 : 0;
    o.onChange = &OnEnabled;
    api->AddOption(&o);
  }
}
