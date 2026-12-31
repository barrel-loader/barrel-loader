// Registro de crasheos.
//
// Cuando una excepción no la atiende nadie, Windows llama al filtro que se puso
// con SetUnhandledExceptionFilter. El nuestro despierta a un hilo que ya estaba
// esperando (el que tronó puede no tener ni pila), ese hilo escribe todo y luego
// el crasheo sigue su curso normal: el filtro del juego y el aviso de Windows.
//
// En ese momento cualquier candado puede estar tomado por el hilo que tronó, así
// que el reporte no pide memoria al heap ni toca el loader lock: usa búferes
// fijos, VirtualQuery, ReadProcessMemory y, donde las funciones normales piden
// memoria por dentro (CreateFile, GetMappedFileName), las de ntdll. Lo más frágil (el volcado) va al final,
// y hay un tope de tiempo para no dejar el juego colgado.
//
// No se alcanzan a ver los cierres que Windows hace sin avisar al programa
// (__fastfail, 0xC0000409).
#include "crash.h"

#include <windows.h>
#include <dbghelp.h>
#include <processsnapshot.h>
#include <psapi.h>
#include <winternl.h>

#include <MinHook.h>

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <iterator>
#include <vector>

#include "log.h"
#include "plugins.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace barrel::crash {
namespace {

constexpr DWORD kTimeoutMs = 20000;
constexpr int kMaxFrames = 64;
constexpr DWORD kHeapCorruption = 0xC0000374;
constexpr wchar_t kFolderMask[] = L"????-??-??_??-??-??";
const wchar_t* const kFiles[] = {L"crash.txt", L"crash.dmp", L"BarrelLoader.log"};

using SetFilter_t = LPTOP_LEVEL_EXCEPTION_FILTER(WINAPI*)(LPTOP_LEVEL_EXCEPTION_FILTER);
using WriteDump_t = decltype(&MiniDumpWriteDump);
using Capture_t = decltype(&PssCaptureSnapshot);
using FreeSnap_t = decltype(&PssFreeSnapshot);
using QuerySnap_t = decltype(&PssQuerySnapshot);

using QueryMemory_t = NTSTATUS(NTAPI*)(HANDLE, void*, int, void*, SIZE_T, SIZE_T*);
using CreateFile_t = decltype(&NtCreateFile);

QueryMemory_t g_queryMemory = nullptr;
CreateFile_t g_createFile = nullptr;
SetFilter_t g_setFilter = nullptr;
LPTOP_LEVEL_EXCEPTION_FILTER volatile g_gameFilter = nullptr;  // el que haya puesto el juego
WriteDump_t g_writeDump = nullptr;
Capture_t g_capture = nullptr;
FreeSnap_t g_freeSnap = nullptr;
QuerySnap_t g_querySnap = nullptr;

wchar_t g_crashDir[MAX_PATH * 2];  // ...\barrel\crashes
wchar_t g_barrelDir[MAX_PATH * 2];
wchar_t g_logPath[MAX_PATH * 2];
char g_exeName[128];
DWORD g_mainThread = 0;

HANDLE g_go = nullptr;
HANDLE g_done = nullptr;
HANDLE g_worker = nullptr;
volatile LONG g_crashed = 0;

// Lo que deja el hilo que tronó.
EXCEPTION_POINTERS* g_ex = nullptr;
DWORD g_thread = 0;
uintptr_t g_stackLo = 0;
uintptr_t g_stackHi = 0;

// ---------------------------------------------------------------------------
// Escribir sin heap
// ---------------------------------------------------------------------------

HANDLE g_out = INVALID_HANDLE_VALUE;
char g_line[1024];

void Out(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(g_line, sizeof g_line - 2, fmt, ap);
  va_end(ap);
  n = std::clamp(n, 0, static_cast<int>(sizeof g_line) - 3);
  g_line[n++] = '\r';
  g_line[n++] = '\n';
  DWORD w;
  WriteFile(g_out, g_line, static_cast<DWORD>(n), &w, nullptr);
}

// CreateDirectory / CreateFile sin heap. La ruta debe ser completa y con '\\'.
enum class Open { Dir, Write, Read };
HANDLE Create(const wchar_t* path, Open how) {
  const bool dir = how == Open::Dir;
  const bool read = how == Open::Read;
  static wchar_t nt[MAX_PATH * 2 + 80];
  if (swprintf_s(nt, L"%ls%ls", std::wcsncmp(path, L"\\\\", 2) == 0 ? L"\\??\\UNC" : L"\\??\\",
                 std::wcsncmp(path, L"\\\\", 2) == 0 ? path + 1 : path) < 0)
    return INVALID_HANDLE_VALUE;
  UNICODE_STRING name;
  name.Buffer = nt;
  name.Length = static_cast<USHORT>(wcslen(nt) * 2);
  name.MaximumLength = name.Length;
  OBJECT_ATTRIBUTES oa;
  InitializeObjectAttributes(&oa, &name, OBJ_CASE_INSENSITIVE, nullptr, nullptr);
  IO_STATUS_BLOCK io;
  HANDLE h = nullptr;
  const NTSTATUS st =
      g_createFile(&h, (dir ? FILE_LIST_DIRECTORY : read ? GENERIC_READ : GENERIC_WRITE) | SYNCHRONIZE, &oa, &io, nullptr,
                   FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | (dir || read ? FILE_SHARE_WRITE : 0),
                   dir ? FILE_OPEN_IF : read ? FILE_OPEN : FILE_OVERWRITE_IF,
                   FILE_SYNCHRONOUS_IO_NONALERT | (dir ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE), nullptr, 0);
  return st >= 0 ? h : INVALID_HANDLE_VALUE;
}

void MakeDir(const wchar_t* path) {
  const HANDLE h = Create(path, Open::Dir);
  if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
}

void Copy(const wchar_t* from, const wchar_t* to) {
  const HANDLE in = Create(from, Open::Read);
  if (in == INVALID_HANDLE_VALUE) return;
  const HANDLE out = Create(to, Open::Write);
  static char buf[64 * 1024];
  DWORD n, w;
  while (out != INVALID_HANDLE_VALUE && ReadFile(in, buf, sizeof buf, &n, nullptr) && n &&
         WriteFile(out, buf, n, &w, nullptr)) {
  }
  if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
  CloseHandle(in);
}

void Utf8(const wchar_t* s, char* out, int cap) {
  if (WideCharToMultiByte(CP_UTF8, 0, s, -1, out, cap, nullptr, nullptr) <= 0) out[0] = 0;
  out[cap - 1] = 0;
}

// ---------------------------------------------------------------------------
// Leer memoria que puede no existir
// ---------------------------------------------------------------------------

bool Read(uintptr_t at, void* out, size_t n) {
  SIZE_T got = 0;
  return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), out, n, &got) && got == n;
}

bool Query(uintptr_t at, MEMORY_BASIC_INFORMATION* m) {
  return VirtualQuery(reinterpret_cast<void*>(at), m, sizeof *m) && m->State == MEM_COMMIT;
}

uintptr_t ModuleBase(uintptr_t at) {
  MEMORY_BASIC_INFORMATION m;
  return Query(at, &m) && m.Type == MEM_IMAGE ? reinterpret_cast<uintptr_t>(m.AllocationBase) : 0;
}

bool IsCode(uintptr_t at) {
  MEMORY_BASIC_INFORMATION m;
  return Query(at, &m) && (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

const plugins::Module* PluginAt(uintptr_t base) {
  for (const auto& p : plugins::Modules()) {
    if (reinterpret_cast<uintptr_t>(p.module) == base) return &p;
  }
  return nullptr;
}

// "BarrelFix.dll+0x1234". GetModuleFileName pide el loader lock.
void Where(uintptr_t at, char* out, int cap) {
  const uintptr_t base = ModuleBase(at);
  if (!base) {
    snprintf(out, cap, "0x%llX", static_cast<unsigned long long>(at));
    return;
  }
  char name[160] = "?";
  if (base == reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))) {
    strcpy_s(name, g_exeName);
  } else {
    struct {
      UNICODE_STRING s;
      wchar_t room[600];
    } file{};
    constexpr int kMappedFilename = 2;
    if (g_queryMemory(GetCurrentProcess(), reinterpret_cast<void*>(base), kMappedFilename, &file, sizeof file - 2,
                      nullptr) >= 0 &&
        file.s.Buffer) {  // termina en 0: el búfer empezó en ceros
      const wchar_t* slash = wcsrchr(file.s.Buffer, L'\\');
      Utf8(slash ? slash + 1 : file.s.Buffer, name, sizeof name);
    }
  }
  snprintf(out, cap, "%s+0x%llX", name, static_cast<unsigned long long>(at - base));
}

// Nombre de la clase de un objeto de C++ con métodos virtuales (RTTI de MSVC).
bool ClassName(uintptr_t object, char* out, int cap) {
  uintptr_t vtable, locator;
  if (!Read(object, &vtable, 8) || (vtable & 7)) return false;
  const uintptr_t base = ModuleBase(vtable);
  if (!base || !Read(vtable - 8, &locator, 8) || ModuleBase(locator) != base) return false;
  uint32_t col[6];  // firma, desplazamiento, cd, tipo, jerarquía, él mismo
  if (!Read(locator, col, sizeof col) || col[0] != 1 || base + col[5] != locator) return false;
  char raw[128];
  if (!Read(base + col[3] + 0x10, raw, sizeof raw) || std::strncmp(raw, ".?A", 3) != 0) return false;
  raw[sizeof raw - 1] = 0;
  snprintf(out, cap, "%s", raw + 4);
  if (char* at = std::strstr(out, "@@")) *at = 0;
  return true;
}

// Qué hay en esa dirección, en pocas palabras.
void Describe(uintptr_t v, char* out, int cap) {
  out[0] = 0;
  if (v < 0x10000) return;
  MEMORY_BASIC_INFORMATION m;
  if (!Query(v, &m)) {
    if (v > 0xFFFFFFFF) snprintf(out, cap, "(no es memoria válida)");
    return;
  }
  char text[160];
  if (ClassName(v, text, sizeof text)) {
    snprintf(out, cap, "objeto %s", text);
  } else if (m.Type == MEM_IMAGE) {
    Where(v, out, cap);
  } else if (v >= g_stackLo && v < g_stackHi) {
    snprintf(out, cap, "(pila)");
  } else {
    char raw[48] = {};
    size_t n = 0;
    if (Read(v, raw, sizeof raw - 1))
      while (raw[n] >= 0x20 && raw[n] < 0x7F) ++n;
    raw[n] = 0;
    if (n >= 4) snprintf(out, cap, "\"%s\"", raw);
  }
}

// ---------------------------------------------------------------------------
// La pila de llamadas
// ---------------------------------------------------------------------------

struct Frame {
  uintptr_t ip;
  bool guess;  // no se pudo seguir la pila; se encontró buscando
};
Frame g_frames[kMaxFrames];
int g_frameCount = 0;

bool AfterCall(uintptr_t at) {
  uint8_t b[7];
  if (!Read(at - 7, b, 7)) return false;
  if (b[2] == 0xE8) return true;
  for (int n = 2; n <= 7; ++n) {  // call [reg+...] / call reg
    if (b[7 - n] == 0xFF && ((b[8 - n] >> 3) & 7) == 2) return true;
  }
  return false;
}

bool Unwind(CONTEXT* c) {
  __try {
    DWORD64 base = 0;
    auto* fn = RtlLookupFunctionEntry(c->Rip, &base, nullptr);
    if (!fn) return false;
    void* data = nullptr;
    DWORD64 frame = 0;
    RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c->Rip, fn, c, &data, &frame, nullptr);
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

void WalkStack(const CONTEXT& from) {
  static CONTEXT c;
  c = from;
  bool guess = false;
  g_frameCount = 0;
  while (g_frameCount < kMaxFrames) {
    g_frames[g_frameCount++] = {c.Rip, guess};
    guess = false;
    const DWORD64 rsp = c.Rsp;
    if (!Unwind(&c)) {
      // Sin datos de la función: si no toca la pila, el regreso está hasta arriba.
      c.Rsp = rsp;
      if (!Read(c.Rsp, &c.Rip, 8)) break;
      c.Rsp += 8;
      if (!IsCode(c.Rip) || !AfterCall(c.Rip)) c.Rip = 1;
    }
    if (c.Rip == 0) break;  // el principio del hilo
    if (c.Rsp <= rsp || c.Rsp > g_stackHi || !IsCode(c.Rip)) {
      // Se perdió el hilo: el siguiente valor de la pila que parezca un regreso.
      uintptr_t at = rsp;
      uintptr_t v = 0;
      for (int i = 0; i < 1024 && at < g_stackHi; ++i, at += 8) {
        if (Read(at, &v, 8) && ModuleBase(v) && IsCode(v) && AfterCall(v)) break;
        v = 0;
      }
      if (!v) break;
      c.Rip = v;
      c.Rsp = at + 8;
      guess = true;
    }
  }
}

// ---------------------------------------------------------------------------
// El reporte
// ---------------------------------------------------------------------------

const char* CodeName(DWORD code) {
  switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "acceso a memoria inválida";
    case EXCEPTION_IN_PAGE_ERROR: return "no se pudo leer una página del disco";
    case EXCEPTION_STACK_OVERFLOW: return "se acabó la pila";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "instrucción inválida";
    case EXCEPTION_PRIV_INSTRUCTION: return "instrucción no permitida";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "división entre cero";
    case EXCEPTION_BREAKPOINT: return "punto de interrupción";
    case kHeapCorruption: return "memoria del heap dañada";
    case 0xE06D7363: return "excepción de C++ que nadie atendió";
    default: return "excepción";
  }
}

void WriteSummary() {
  const EXCEPTION_RECORD& r = *g_ex->ExceptionRecord;
  const auto at = reinterpret_cast<uintptr_t>(r.ExceptionAddress);
  char where[256];
  Where(at, where, sizeof where);
  Out("Qué:     %s (0x%08lX)", CodeName(r.ExceptionCode), r.ExceptionCode);
  if ((r.ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r.ExceptionCode == EXCEPTION_IN_PAGE_ERROR) &&
      r.NumberParameters >= 2) {
    const ULONG_PTR how = r.ExceptionInformation[0];
    Out("         quiso %s 0x%llX", how == 0 ? "leer" : how == 1 ? "escribir en" : "ejecutar",
        static_cast<unsigned long long>(r.ExceptionInformation[1]));
  }
  Out("Dónde:   %s", where);
  Out("Hilo:    T%05lu%s", g_thread, g_thread == g_mainThread ? " (el principal)" : "");
}

// Los plugins que salen en la pila. Que no salga ninguno no los descarta.
void WriteVerdict() {
  const uintptr_t own = reinterpret_cast<uintptr_t>(&__ImageBase);
  Out("");
  bool any = false;
  for (const auto& p : plugins::Modules()) {
    for (int i = 0; i < g_frameCount; ++i) {
      if (ModuleBase(g_frames[i].ip) != reinterpret_cast<uintptr_t>(p.module)) continue;
      Out("Barrel Plugin en la pila: %s (%s)", p.name.c_str(), i == 0 ? "ahí tronó" : "llamó a lo que tronó");
      any = true;
      break;
    }
  }
  for (int i = 0; i < g_frameCount && !any; ++i) {
    if (ModuleBase(g_frames[i].ip) != own) continue;
    Out("Ningún Barrel Plugin en la pila, pero sí Barrel Loader.");
    any = true;
  }
  if (!any) Out("Ningún Barrel Plugin en la pila.");
  Out("(No prueba quién tuvo la culpa: un plugin pudo dañar algo antes y tronar después en otra parte.)");
}

void WriteStack() {
  Out("");
  Out("--- Pila de llamadas (la primera es donde tronó; \"?\" = encontrada buscando, puede no ser)");
  for (int i = 0; i < g_frameCount; ++i) {
    const uintptr_t ip = g_frames[i].ip;
    const uintptr_t base = ModuleBase(ip);
    char where[256];
    char fn[64] = "";
    Where(ip, where, sizeof where);
    DWORD64 b = 0;
    if (auto* f = base ? RtlLookupFunctionEntry(i ? ip - 1 : ip, &b, nullptr) : nullptr)
      snprintf(fn, sizeof fn, "  (función +0x%lX)", f->BeginAddress);
    Out("%2d%c %s%s%s", i, g_frames[i].guess ? '?' : ' ', where, fn, PluginAt(base) ? "  <- Barrel Plugin" : "");
  }
}

void WriteRegisters() {
  const CONTEXT& c = *g_ex->ContextRecord;
  const struct {
    const char* name;
    DWORD64 value;
  } regs[] = {{"rax", c.Rax}, {"rbx", c.Rbx}, {"rcx", c.Rcx}, {"rdx", c.Rdx}, {"rsi", c.Rsi}, {"rdi", c.Rdi},
              {"rbp", c.Rbp}, {"rsp", c.Rsp}, {"r8", c.R8},   {"r9", c.R9},   {"r10", c.R10}, {"r11", c.R11},
              {"r12", c.R12}, {"r13", c.R13}, {"r14", c.R14}, {"r15", c.R15}, {"rip", c.Rip}};
  Out("");
  Out("--- Registros");
  for (const auto& r : regs) {
    char what[256];
    Describe(r.value, what, sizeof what);
    Out("%-3s %016llX  %s", r.name, r.value, what);
  }
  uint8_t code[16];
  if (Read(c.Rip, code, sizeof code)) {
    char hex[64];
    int n = 0;
    for (uint8_t b : code) n += snprintf(hex + n, sizeof hex - n, "%02X ", b);
    Out("código en rip: %s", hex);
  }
}

// Objetos del juego a los que apunta la pila: dice con qué estaba trabajando.
void WriteObjects() {
  Out("");
  Out("--- Objetos que aparecen en la pila");
  static uintptr_t seen[40];
  size_t count = 0;
  const uintptr_t rsp = g_ex->ContextRecord->Rsp & ~uintptr_t{7};
  for (uintptr_t at = rsp; at < g_stackHi && at < rsp + 0x4000 && count < std::size(seen); at += 8) {
    uintptr_t v;
    char name[160];
    if (!Read(at, &v, 8)) break;
    if (v < 0x10000 || (v & 7) || (v >= g_stackLo && v < g_stackHi)) continue;
    if (std::find(seen, seen + count, v) != seen + count || !ClassName(v, name, sizeof name)) continue;
    seen[count++] = v;
    Out("[rsp+0x%04llX] %016llX  %s", static_cast<unsigned long long>(at - rsp), static_cast<unsigned long long>(v), name);
  }
  if (!count) Out("(ninguno)");
}

void WriteRest() {
  MEMORYSTATUSEX ms{sizeof ms};
  PROCESS_MEMORY_COUNTERS_EX pm{};
  GlobalMemoryStatusEx(&ms);
  K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm), sizeof pm);
  Out("");
  Out("--- Memoria");
  Out("El juego usa %llu MB. Libres: %llu MB de RAM, %llu MB contando el archivo de paginación.",
      static_cast<unsigned long long>(pm.PrivateUsage >> 20), ms.ullAvailPhys >> 20, ms.ullAvailPageFile >> 20);

  Out("");
  Out("--- Barrel Plugins cargados (fecha = cuándo se compiló, UTC)");
  for (const auto& p : plugins::Modules()) {
    const auto base = reinterpret_cast<uintptr_t>(p.module);
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    SYSTEMTIME st{};
    if (Read(base, &dos, sizeof dos) && Read(base + dos.e_lfanew, &nt, sizeof nt)) {
      ULARGE_INTEGER t;
      t.QuadPart = (nt.FileHeader.TimeDateStamp + 11644473600ull) * 10000000ull;
      const FILETIME ft{t.LowPart, t.HighPart};
      FileTimeToSystemTime(&ft, &st);
    }
    Out("%-18s v%-8s %04u-%02u-%02u %02u:%02u  en %p", p.name.c_str(), plugins::FileVersion(p.module).c_str(), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
        static_cast<void*>(p.module));
  }

  Out("");
  Out("--- Lo último que anotaron los plugins");
  for (int i = log::kRecent; i > 0; --i) {
    if (const char* line = log::Recent(i)) Out("%s", line);
  }
}

// Un paso que truene o se quede a medias no debe llevarse a los demás.
void Try(void (*step)(), const char* name) {
  __try {
    step();
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    Out("(no se pudo: %s)", name);
  }
}

// ---------------------------------------------------------------------------
// El volcado
// ---------------------------------------------------------------------------

struct DumpState {
  bool snapshot;
  int reg;
};

// Los datos globales solo del juego y de lo de Barrel: los de todas las DLL de
// Windows y del driver son decenas de MB que no dicen nada.
BOOL CALLBACK DumpCallback(void* param, MINIDUMP_CALLBACK_INPUT* in, MINIDUMP_CALLBACK_OUTPUT* out) {
  auto* state = static_cast<DumpState*>(param);
  switch (in->CallbackType) {
    case IsProcessSnapshotCallback:
      if (state->snapshot) out->Status = S_FALSE;
      return TRUE;
    case ModuleCallback: {
      const auto base = static_cast<uintptr_t>(in->Module.BaseOfImage);
      if (base != reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) &&
          base != reinterpret_cast<uintptr_t>(&__ImageBase) && !PluginAt(base))
        out->ModuleWriteFlags &= ~static_cast<ULONG>(ModuleWriteDataSeg);
      return TRUE;
    }
    case MemoryCallback: {
      // Lo que rodea a donde apuntan los registros; la pila ya viene.
      const CONTEXT& c = *g_ex->ContextRecord;
      const DWORD64* regs = &c.Rax;  // rax..r15, en orden
      while (state->reg < 16) {
        const uintptr_t v = regs[state->reg++];
        MEMORY_BASIC_INFORMATION m;
        if (v < 0x10000 || (v >= g_stackLo && v < g_stackHi) || !Query(v, &m) || m.Type == MEM_IMAGE ||
            (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
          continue;
        const auto lo = reinterpret_cast<uintptr_t>(m.BaseAddress);
        const uintptr_t from = std::max(lo, (v & ~uintptr_t{0xF}) - 0x100);
        out->MemoryBase = from;
        out->MemorySize = static_cast<ULONG>(std::min<uintptr_t>(lo + m.RegionSize - from, 0x1000));
        return TRUE;
      }
      return FALSE;
    }
    default:
      return TRUE;
  }
}

wchar_t g_dir[MAX_PATH * 2 + 32];  // la carpeta de este crasheo

void WriteDump() {
  Out("");
  Out("Volcado: empezando (si esto es lo último que dice, se atoró)");
  wchar_t path[MAX_PATH * 2 + 64];
  swprintf_s(path, L"%ls\\crash.dmp", g_dir);
  if (!g_writeDump) {
    Out("Volcado: no hay dbghelp.dll");
    return;
  }
  HANDLE f = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) {
    Out("Volcado: no se pudo crear el archivo (error %lu)", GetLastError());
    return;
  }
  MINIDUMP_EXCEPTION_INFORMATION ei{g_thread, g_ex, FALSE};
  // Sobre una copia del proceso: así no se detienen los demás hilos y, si esto se
  // atora, el tope de tiempo del filtro todavía funciona.
  DumpState state{};
  HPSS snap = nullptr;
  if (g_capture && g_capture(GetCurrentProcess(),
                             PSS_CAPTURE_VA_CLONE | PSS_CAPTURE_THREADS | PSS_CAPTURE_THREAD_CONTEXT, CONTEXT_ALL,
                             &snap) == ERROR_SUCCESS)
    state.snapshot = true;
  MINIDUMP_CALLBACK_INFORMATION cb{&DumpCallback, &state};
  const auto type = static_cast<MINIDUMP_TYPE>(MiniDumpWithDataSegs | MiniDumpWithIndirectlyReferencedMemory |
                                               MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules |
                                               MiniDumpIgnoreInaccessibleMemory);
  const BOOL ok = g_writeDump(state.snapshot ? static_cast<HANDLE>(snap) : GetCurrentProcess(), GetCurrentProcessId(),
                              f, type, &ei, nullptr, &cb);
  const DWORD err = GetLastError();
  if (state.snapshot) {
    // La copia es un proceso sin hilos. En el juego llegó a quedarse viva después
    // de PssFreeSnapshot, ocupando el exe y las DLL hasta reiniciar; terminarla
    // a mano suelta los archivos aunque alguien más tenga abierto el proceso.
    PSS_VA_CLONE_INFORMATION clone{};
    const bool gotClone = g_querySnap && g_querySnap(snap, PSS_QUERY_VA_CLONE_INFORMATION, &clone, sizeof clone) ==
                                             ERROR_SUCCESS && clone.VaCloneHandle;
    // Ese handle no trae permiso de terminar: se abre otra vez por su id.
    const HANDLE killer = gotClone ? OpenProcess(PROCESS_TERMINATE, FALSE, GetProcessId(clone.VaCloneHandle)) : nullptr;
    const BOOL ended = killer && TerminateProcess(killer, 0);
    const DWORD endErr = GetLastError();
    if (killer) CloseHandle(killer);
    g_freeSnap(GetCurrentProcess(), snap);
    if (!ended) Out("Copia del proceso: no se pudo terminar (error %lu); puede quedar ocupando archivos", endErr);
  }
  LARGE_INTEGER size{};
  GetFileSizeEx(f, &size);
  CloseHandle(f);
  if (ok) {
    Out("Volcado: crash.dmp (%.1f MB)", static_cast<double>(size.QuadPart) / 1048576.0);
  } else {
    Out("Volcado: falló (error 0x%08lX)", err);
    DeleteFileW(path);
  }
}

// ---------------------------------------------------------------------------

void WriteAll() {
  SYSTEMTIME st;
  GetLocalTime(&st);
  MakeDir(g_barrelDir);
  MakeDir(g_crashDir);
  swprintf_s(g_dir, L"%ls\\%04u-%02u-%02u_%02u-%02u-%02u", g_crashDir, st.wYear, st.wMonth, st.wDay, st.wHour,
             st.wMinute, st.wSecond);
  MakeDir(g_dir);

  wchar_t path[MAX_PATH * 2 + 64];
  swprintf_s(path, L"%ls\\crash.txt", g_dir);
  g_out = Create(path, Open::Write);
  if (g_out == INVALID_HANDLE_VALUE) return;
  DWORD w;
  WriteFile(g_out, "\xEF\xBB\xBF", 3, &w, nullptr);
  Out("Barrel Loader v%s: reporte de crasheo", BARREL_VERSION);
  Out("");
  Out("Juego:   %s", g_exeName);
  Out("Cuándo:  %04u-%02u-%02u %02u:%02u:%02u, a los %.1f s de abrirlo", st.wYear, st.wMonth, st.wDay, st.wHour,
      st.wMinute, st.wSecond, log::NowMs() / 1000.0);

  Try(WriteSummary, "qué y dónde");
  Try([] { WalkStack(*g_ex->ContextRecord); }, "seguir la pila");
  Try(WriteVerdict, "plugins en la pila");
  Try(WriteStack, "pila de llamadas");
  Try(WriteRegisters, "registros");
  Try(WriteObjects, "objetos");
  Try(WriteRest, "memoria y plugins");
  FlushFileBuffers(g_out);

  // El log se borra al volver a abrir el juego.
  swprintf_s(path, L"%ls\\BarrelLoader.log", g_dir);
  Copy(g_logPath, path);

  Try(WriteDump, "volcado");
  CloseHandle(g_out);
}

DWORD WINAPI Worker(void*) {
  // La primera vez que un hilo usa el CRT, el CRT pide memoria: que sea ahora.
  snprintf(g_line, sizeof g_line, "%.1f %ls", 1.5, L"x");
  WaitForSingleObject(g_go, INFINITE);
  WriteAll();
  SetEvent(g_done);
  return 0;
}

void Report(EXCEPTION_POINTERS* ex) {
  if (InterlockedCompareExchange(&g_crashed, 1, 0) != 0) {
    // Ya tronó otro hilo: que termine su reporte.
    if (GetCurrentThreadId() != GetThreadId(g_worker)) WaitForSingleObject(g_done, kTimeoutMs);
    return;
  }
  g_ex = ex;
  g_thread = GetCurrentThreadId();
  const auto* tib = reinterpret_cast<NT_TIB*>(NtCurrentTeb());
  g_stackLo = reinterpret_cast<uintptr_t>(tib->StackLimit);
  g_stackHi = reinterpret_cast<uintptr_t>(tib->StackBase);
  if (WaitForSingleObject(g_worker, 0) == WAIT_OBJECT_0) {
    // Tronó al cerrarse el juego, cuando Windows ya quitó los demás hilos.
    WriteAll();
    SetEvent(g_done);
    return;
  }
  SetEvent(g_go);
  const HANDLE wait[] = {g_done, g_worker};
  WaitForMultipleObjects(2, wait, FALSE, kTimeoutMs);
}

LONG WINAPI Filter(EXCEPTION_POINTERS* ex) {
  Report(ex);
  const auto game = g_gameFilter;
  return game ? game(ex) : EXCEPTION_CONTINUE_SEARCH;
}

// El heap dañado no pasa por el filtro de arriba.
LONG CALLBACK OnHeapCorruption(EXCEPTION_POINTERS* ex) {
  if (ex->ExceptionRecord->ExceptionCode == kHeapCorruption) Report(ex);
  return EXCEPTION_CONTINUE_SEARCH;
}

// Si el juego (o su CRT) pone otro filtro, el nuestro sigue primero y lo llama.
LPTOP_LEVEL_EXCEPTION_FILTER WINAPI Hook_SetFilter(LPTOP_LEVEL_EXCEPTION_FILTER f) {
  return static_cast<LPTOP_LEVEL_EXCEPTION_FILTER>(
      InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&g_gameFilter), reinterpret_cast<void*>(f)));
}

// Borra los crasheos más viejos: solo carpetas con nombre de fecha y solo los
// archivos que escribimos aquí. Si alguien guardó algo más ahí, la carpeta se queda.
void Prune(int keep) {
  std::vector<std::wstring> dirs;
  const std::wstring root = std::wstring(g_crashDir) + L"\\";
  WIN32_FIND_DATAW fd;
  HANDLE h = FindFirstFileW((root + kFolderMask).c_str(), &fd);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    const std::wstring name = fd.cFileName;
    if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
        name.size() == std::size(kFolderMask) - 1 &&
        name.find_first_not_of(L"0123456789-_") == std::wstring::npos)
      dirs.push_back(name);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  std::sort(dirs.begin(), dirs.end());
  if (!dirs.empty())
    log::Write("crasheos: hay %zu en barrel\\crashes, el último: %ls", dirs.size(), dirs.back().c_str());
  for (size_t i = 0; i + keep < dirs.size(); ++i) {
    for (const wchar_t* f : kFiles) DeleteFileW((root + dirs[i] + L"\\" + f).c_str());
    RemoveDirectoryW((root + dirs[i]).c_str());
  }
}

}  // namespace

void Install(const std::wstring& gameDir, const std::wstring& ini) {
  if (!GetPrivateProfileIntW(L"CrashLog", L"Enabled", 1, ini.c_str())) {
    log::Write("crasheos: desactivado en el ini ([CrashLog] Enabled=0)");
    return;
  }
  const int keep = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"CrashLog", L"Keep", 10, ini.c_str())), 1, 100);
  const std::wstring barrelDir = gameDir + L"barrel";
  const std::wstring crashDir = barrelDir + L"\\crashes";
  const std::wstring logPath = gameDir + L"BarrelLoader.log";
  if (logPath.size() >= std::size(g_logPath)) return;
  wcscpy_s(g_barrelDir, barrelDir.c_str());
  wcscpy_s(g_crashDir, crashDir.c_str());
  wcscpy_s(g_logPath, logPath.c_str());
  wchar_t exe[MAX_PATH * 2] = {};
  GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)) - 1);
  const wchar_t* slash = wcsrchr(exe, L'\\');
  Utf8(slash ? slash + 1 : exe, g_exeName, sizeof g_exeName);
  g_mainThread = GetCurrentThreadId();
  Prune(keep);

  if (HMODULE dbg = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
    g_writeDump = reinterpret_cast<WriteDump_t>(GetProcAddress(dbg, "MiniDumpWriteDump"));
  HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
  HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
  g_queryMemory = reinterpret_cast<QueryMemory_t>(GetProcAddress(ntdll, "NtQueryVirtualMemory"));
  g_createFile = reinterpret_cast<CreateFile_t>(GetProcAddress(ntdll, "NtCreateFile"));
  if (!g_queryMemory || !g_createFile) return;
  g_capture = reinterpret_cast<Capture_t>(GetProcAddress(k32, "PssCaptureSnapshot"));
  g_freeSnap = reinterpret_cast<FreeSnap_t>(GetProcAddress(k32, "PssFreeSnapshot"));
  g_querySnap = reinterpret_cast<QuerySnap_t>(GetProcAddress(k32, "PssQuerySnapshot"));
  if (!g_freeSnap || !g_querySnap) g_capture = nullptr;

  g_go = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  g_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  g_worker = CreateThread(nullptr, 256 * 1024, &Worker, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
  if (!g_go || !g_done || !g_worker) {
    log::Write("crasheos: ERROR, no se pudo preparar el hilo (error %lu)", GetLastError());
    return;
  }

  g_gameFilter = SetUnhandledExceptionFilter(&Filter);
  AddVectoredExceptionHandler(0, &OnHeapCorruption);
  void* target = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "SetUnhandledExceptionFilter"));
  const bool hooked = target &&
                      MH_CreateHook(target, reinterpret_cast<void*>(&Hook_SetFilter),
                                    reinterpret_cast<void**>(&g_setFilter)) == MH_OK &&
                      MH_EnableHook(target) == MH_OK;
  log::Write("crasheos: listo (se guardan los últimos %d)%s", keep,
             hooked ? "" : "; ojo: si el juego pone su propio filtro, se pierde el nuestro");
}

}  // namespace barrel::crash
