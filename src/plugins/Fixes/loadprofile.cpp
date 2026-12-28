// En qué se va el tiempo de cada carga (solo con [Diagnostics] Enabled=1).
//
// Cuando el hilo de carga abre un mapa, durante 1.8 s se mira cada milisegundo
// en qué función va el hilo principal y quién la llamó. Cada muestra detiene el
// hilo solo mientras se copia un pedazo de su pila (microsegundos); mientras está
// detenido no se pide memoria ni se toma ningún candado, porque podría tenerlo él.
// Las llamadas se sacan después, de la copia: los registros que apuntan a la pila
// de verdad se mueven a la copia antes de cada paso.
//
// Sale en %TEMP%\BarrelCargas.txt, nuevo cada vez que se abre el juego.
#include "loadprofile.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace loadprofile {

std::atomic<uint32_t> g_waiter{0};

namespace {

constexpr int kFrames = 40, kSamples = 1900, kLoads = 80;
constexpr double kSampleMs = 1800.0;
constexpr size_t kStack = 48 * 1024;

struct Sample {
  float ms;
  int n;
  uintptr_t at[kFrames];
};

LogFn g_log = nullptr;
HANDLE g_event = nullptr;
std::atomic<bool> g_busy{false};
char g_name[64];
Sample g_samples[kSamples];
alignas(16) uint8_t g_copy[kStack];

double Now() {
  LARGE_INTEGER a, f;
  QueryPerformanceCounter(&a);
  QueryPerformanceFrequency(&f);
  return 1000.0 * a.QuadPart / f.QuadPart;
}

bool Take(HANDLE thread, CONTEXT& c, uintptr_t& low, size_t& size) {
  if (SuspendThread(thread) == static_cast<DWORD>(-1)) return false;
  c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
  bool ok = GetThreadContext(thread, &c) != 0;
  if (ok) {
    MEMORY_BASIC_INFORMATION m;
    ok = VirtualQuery(reinterpret_cast<void*>(c.Rsp), &m, sizeof m) != 0;
    if (ok) {
      low = c.Rsp;
      size = std::min(kStack, reinterpret_cast<uintptr_t>(m.BaseAddress) + m.RegionSize - low);
      std::memcpy(g_copy, reinterpret_cast<void*>(low), size);
    }
  }
  ResumeThread(thread);
  return ok;
}

int Walk(CONTEXT& c, uintptr_t low, size_t size, uintptr_t* out) {
  const auto copy = reinterpret_cast<uintptr_t>(g_copy);
  const auto move = [&](DWORD64& r) {
    if (r >= low && r < low + size) r = r - low + copy;
  };
  int n = 0;
  __try {
    while (n < kFrames && c.Rip) {
      out[n++] = c.Rip;
      for (DWORD64* r : {&c.Rsp, &c.Rbp, &c.Rbx, &c.Rsi, &c.Rdi, &c.R12, &c.R13, &c.R14, &c.R15}) move(*r);
      if (c.Rsp < copy || c.Rsp + 8 > copy + size) break;
      DWORD64 base = 0;
      auto* fn = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
      if (!fn) {  // hoja, o el salto de un gancho
        c.Rip = *reinterpret_cast<DWORD64*>(c.Rsp);
        c.Rsp += 8;
        continue;
      }
      void* data = nullptr;
      DWORD64 frame = 0;
      RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, fn, &c, &data, &frame, nullptr);
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
  }
  return n;
}

void Write(FILE* f, int count) {
  std::fprintf(f, "# %s, %d muestras\n", g_name, count);
  for (int i = 0; i < count; ++i) {
    const Sample& s = g_samples[i];
    std::fprintf(f, "%.1f", s.ms);
    for (int k = 0; k < s.n; ++k) {
      HMODULE m = nullptr;
      GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         reinterpret_cast<LPCWSTR>(s.at[k]), &m);
      static const HMODULE exe = GetModuleHandleW(nullptr);
      if (m == exe) {
        std::fprintf(f, " %llX", static_cast<unsigned long long>(s.at[k] - reinterpret_cast<uintptr_t>(m)));
      } else if (m) {
        char path[MAX_PATH] = "";
        GetModuleFileNameA(m, path, MAX_PATH);
        const char* name = std::strrchr(path, '\\');
        std::fprintf(f, " %s+%llX", name ? name + 1 : path,
                     static_cast<unsigned long long>(s.at[k] - reinterpret_cast<uintptr_t>(m)));
      } else {
        std::fprintf(f, " ?");
      }
    }
    std::fputc('\n', f);
  }
  std::fflush(f);
}

DWORD WINAPI Thread(void*) {
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
  wchar_t temp[MAX_PATH] = L"";
  GetTempPathW(MAX_PATH, temp);
  FILE* f = nullptr;
  if (_wfopen_s(&f, (std::wstring(temp) + L"BarrelCargas.txt").c_str(), L"w") || !f) return 0;
  HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  if (!timer) return 0;
  const auto nap = [&] {
    LARGE_INTEGER due;
    due.QuadPart = -9000;  // 0.9 ms
    SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
    WaitForSingleObject(timer, 50);
  };
  for (int load = 0; load < kLoads; ++load) {
    WaitForSingleObject(g_event, INFINITE);
    const double start = Now();
    DWORD tid = 0;
    while (!(tid = g_waiter.load()) && Now() - start < 50.0) nap();
    HANDLE thread = tid && tid != GetCurrentThreadId()
                        ? OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, tid)
                        : nullptr;
    int count = 0;
    while (thread && count < kSamples) {
      const double t = Now() - start;
      if (t > kSampleMs) break;
      alignas(16) CONTEXT c{};
      uintptr_t low = 0;
      size_t size = 0;
      if (!Take(thread, c, low, size)) break;
      Sample& s = g_samples[count++];
      s.ms = static_cast<float>(t);
      s.n = Walk(c, low, size, s.at);
      nap();
    }
    if (thread) CloseHandle(thread);
    if (count) {
      Write(f, count);
      g_log("Fixes[carga]: %s: %d muestras del hilo %lu en %%TEMP%%\\BarrelCargas.txt", g_name, count, tid);
    } else {
      --load;
    }
    g_busy.store(false);
  }
  std::fclose(f);
  return 0;
}

}  // namespace

void Start(LogFn log) {
  g_log = log;
  g_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  HANDLE h = g_event ? CreateThread(nullptr, 0, &Thread, nullptr, 0, nullptr) : nullptr;
  if (h) CloseHandle(h);
}

void Trigger(const char* name) {
  if (!g_event || g_busy.exchange(true)) return;
  strncpy_s(g_name, name, _TRUNCATE);
  SetEvent(g_event);
}

}  // namespace loadprofile
