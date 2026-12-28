// Modo diagnóstico: mide funciones de entrada (XInput, DirectInput 8,
// SetupAPI/CfgMgr/HID, aperturas de dispositivos) y la duración de cada frame
// (Present). Registra las llamadas lentas, los frames largos (HITCH) y un
// resumen periódico con conteos y tiempos.
#define DIRECTINPUT_VERSION 0x0800
#include "diag.h"

#include <windows.h>
#include <d3d11.h>
#include <dinput.h>
#include <dxgi1_2.h>
#include <intrin.h>
#include <xinput.h>

#include <MinHook.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

#include "log.h"
#include "proxy.h"

#pragma intrinsic(_ReturnAddress)

namespace barrel::diag {
namespace {

Config g_cfg;
std::atomic<bool> g_on{false};
std::atomic<DWORD> g_renderTid{0};
MenuHooks g_menu;  // ver SetMenuHooks

// ---------------------------------------------------------------------------
// Estadísticas
// ---------------------------------------------------------------------------

struct Stat {
  char name[72] = {};
  std::atomic<uint64_t> count{0};
  std::atomic<uint64_t> slow{0};
  std::atomic<uint64_t> totalUs{0};
  std::atomic<uint64_t> maxUs{0};  // máximo del intervalo actual (el resumen lo reinicia)
  // Solo los usa el hilo del resumen.
  uint64_t prevCount = 0, prevSlow = 0, prevTotalUs = 0;
};

constexpr int kMaxStats = 128;
Stat g_stats[kMaxStats];
std::atomic<int> g_numStats{0};

Stat* NewStat(const char* fmt, ...) {
  int i = g_numStats.fetch_add(1);
  if (i >= kMaxStats) {
    g_numStats = kMaxStats;
    i = kMaxStats - 1;
  }
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(g_stats[i].name, sizeof g_stats[i].name, fmt, ap);
  va_end(ap);
  return &g_stats[i];
}

void AtomicMax(std::atomic<uint64_t>& a, uint64_t v) {
  uint64_t cur = a.load(std::memory_order_relaxed);
  while (v > cur && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {
  }
}

// Llamadas lentas acumuladas desde el último Present (para la línea HITCH).
std::atomic<uint32_t> g_slowSinceFrame{0};
std::atomic<uint64_t> g_slowUsSinceFrame{0};

struct Measured {
  double ms;
  bool slow;
  bool log;
};

Measured Record(Stat* s, int64_t t0, bool always) {
  const int64_t t1 = log::Qpc();
  if (!s) return {0, false, false};
  const double ms = log::QpcToMs(t1 - t0);
  const auto us = static_cast<uint64_t>(ms * 1000.0);
  s->count.fetch_add(1, std::memory_order_relaxed);
  s->totalUs.fetch_add(us, std::memory_order_relaxed);
  AtomicMax(s->maxUs, us);
  const bool slow = ms >= g_cfg.slowCallMs;
  if (slow) {
    s->slow.fetch_add(1, std::memory_order_relaxed);
    g_slowSinceFrame.fetch_add(1, std::memory_order_relaxed);
    g_slowUsSinceFrame.fetch_add(us, std::memory_order_relaxed);
  }
  return {ms, slow, slow || always};
}

void DescribeAddress(void* addr, char* out, size_t cap) {
  HMODULE m = nullptr;
  if (addr && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                     GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                 static_cast<LPCWSTR>(addr), &m)) {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(m, path, MAX_PATH);
    const wchar_t* base = wcsrchr(path, L'\\');
    base = base ? base + 1 : path;
    snprintf(out, cap, "%ls+0x%llX", base,
             static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(addr) -
                                             reinterpret_cast<uintptr_t>(m)));
  } else {
    snprintf(out, cap, "%p", addr);
  }
}

void Emit(const Measured& m, const Stat* s, void* caller, const char* fmt, ...) {
  const DWORD err = GetLastError();
  char detail[320] = {};
  if (fmt) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(detail, sizeof detail, fmt, ap);
    va_end(ap);
  }
  char from[160];
  DescribeAddress(caller, from, sizeof from);
  const bool render = GetCurrentThreadId() == g_renderTid.load(std::memory_order_relaxed);
  log::Write("%s %-38s %8.3f ms  %s  [desde %s%s]", m.slow ? "SLOW" : "CALL", s->name, m.ms,
             detail, from, render ? ", hilo de render" : "");
  SetLastError(err);
}

#define DIAG_FINISH(stat, t0, always, caller, ...)                \
  do {                                                            \
    const Measured diag_m_ = Record((stat), (t0), (always));      \
    if (diag_m_.log) Emit(diag_m_, (stat), (caller), __VA_ARGS__); \
  } while (0)

bool HookTarget(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_ERROR_ALREADY_CREATED) return true;  // función compartida (p. ej. A y W): ya medida
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK)
    log::Write("diag: no se pudo hookear %s en %p (%s)", what, target, MH_StatusToString(st));
  return st == MH_OK;
}

// ---------------------------------------------------------------------------
// XInput (una instancia de plantilla por DLL)
// ---------------------------------------------------------------------------

using XGetState_t = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
using XSetState_t = DWORD(WINAPI*)(DWORD, XINPUT_VIBRATION*);
using XGetCaps_t = DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*);

constexpr const wchar_t* kXInputDlls[] = {L"xinput1_3.dll", L"xinput1_4.dll", L"xinput9_1_0.dll",
                                          L"xinput1_2.dll", L"xinput1_1.dll"};
constexpr DWORD kUnknown = 0xFFFFFFFF;
std::atomic<DWORD> g_xiLast[std::size(kXInputDlls)][4];

const char* XiResult(DWORD r) {
  switch (r) {
    case ERROR_SUCCESS: return "conectado";
    case ERROR_DEVICE_NOT_CONNECTED: return "NO conectado";
    case kUnknown: return "(primera llamada)";
    default: return "error";
  }
}

template <int M>
struct Xi {
  static inline XGetState_t oGet = nullptr, oGetEx = nullptr;
  static inline XSetState_t oSet = nullptr;
  static inline XGetCaps_t oCaps = nullptr;
  static inline Stat *sGet = nullptr, *sGetEx = nullptr, *sSet = nullptr, *sCaps = nullptr;

  static void Track(DWORD pad, DWORD r, const char* fn) {
    if (pad >= 4) return;
    const DWORD prev = g_xiLast[M][pad].exchange(r);
    if (prev != r)
      log::Write("XInput %ls pad %lu: %s -> %s (vía %s)", kXInputDlls[M], pad, XiResult(prev),
                 XiResult(r), fn);
  }

  static DWORD WINAPI Get(DWORD pad, XINPUT_STATE* st) {
    const int64_t t0 = log::Qpc();
    const DWORD r = oGet(pad, st);
    DIAG_FINISH(sGet, t0, false, _ReturnAddress(), "pad %lu -> %s", pad, XiResult(r));
    if (g_menu.xinput) g_menu.xinput(pad, r, st);
    Track(pad, r, "XInputGetState");
    return r;
  }
  static DWORD WINAPI GetEx(DWORD pad, XINPUT_STATE* st) {
    const int64_t t0 = log::Qpc();
    const DWORD r = oGetEx(pad, st);
    DIAG_FINISH(sGetEx, t0, false, _ReturnAddress(), "pad %lu -> %s", pad, XiResult(r));
    if (g_menu.xinput) g_menu.xinput(pad, r, st);
    Track(pad, r, "XInputGetStateEx");
    return r;
  }
  static DWORD WINAPI Set(DWORD pad, XINPUT_VIBRATION* v) {
    const int64_t t0 = log::Qpc();
    const DWORD r = oSet(pad, v);
    DIAG_FINISH(sSet, t0, false, _ReturnAddress(), "pad %lu -> %s", pad, XiResult(r));
    return r;
  }
  static DWORD WINAPI Caps(DWORD pad, DWORD flags, XINPUT_CAPABILITIES* c) {
    const int64_t t0 = log::Qpc();
    const DWORD r = oCaps(pad, flags, c);
    DIAG_FINISH(sCaps, t0, false, _ReturnAddress(), "pad %lu flags 0x%lx -> %s", pad, flags,
                XiResult(r));
    Track(pad, r, "XInputGetCapabilities");
    return r;
  }
};

// ---------------------------------------------------------------------------
// SetupAPI / CfgMgr / HID / aperturas de dispositivos
// ---------------------------------------------------------------------------

using SetupDiGetClassDevsW_t = void*(WINAPI*)(const GUID*, const wchar_t*, HWND, DWORD);
using CM_Get_Device_Interface_ListW_t = DWORD(WINAPI*)(GUID*, wchar_t*, wchar_t*, ULONG, ULONG);
using HidD_GetAttributes_t = BOOLEAN(WINAPI*)(HANDLE, void*);
using CreateFileW_t = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD,
                                      HANDLE);

SetupDiGetClassDevsW_t oSetupDiGetClassDevsW = nullptr;
CM_Get_Device_Interface_ListW_t oCMGetDeviceInterfaceListW = nullptr;
HidD_GetAttributes_t oHidDGetAttributes = nullptr;
CreateFileW_t oCreateFileW = nullptr;
Stat *sSetupDiGetClassDevsW = nullptr, *sCMGetDeviceInterfaceListW = nullptr,
     *sHidDGetAttributes = nullptr, *sCreateFileDevice = nullptr;

void* WINAPI HkSetupDiGetClassDevsW(const GUID* cls, const wchar_t* en, HWND w, DWORD flags) {
  const int64_t t0 = log::Qpc();
  void* r = oSetupDiGetClassDevsW(cls, en, w, flags);
  DIAG_FINISH(sSetupDiGetClassDevsW, t0, false, _ReturnAddress(), "flags 0x%lx", flags);
  return r;
}

DWORD WINAPI HkCMGetDeviceInterfaceListW(GUID* cls, wchar_t* id, wchar_t* buf, ULONG len,
                                         ULONG flags) {
  const int64_t t0 = log::Qpc();
  const DWORD r = oCMGetDeviceInterfaceListW(cls, id, buf, len, flags);
  DIAG_FINISH(sCMGetDeviceInterfaceListW, t0, false, _ReturnAddress(), "cr=%lu", r);
  return r;
}

BOOLEAN WINAPI HkHidDGetAttributes(HANDLE h, void* attr) {
  const int64_t t0 = log::Qpc();
  const BOOLEAN r = oHidDGetAttributes(h, attr);
  DIAG_FINISH(sHidDGetAttributes, t0, false, _ReturnAddress(), "ok=%d", r);
  return r;
}

// Rutas de dispositivo: "\\?\hid#...", "\\.\..." (pero no "\\?\C:\...").
bool IsDevicePath(LPCWSTR n) {
  return n && n[0] == L'\\' && n[1] == L'\\' && (n[2] == L'?' || n[2] == L'.') && n[3] == L'\\' &&
         n[4] && n[5] != L':' && _wcsnicmp(n + 4, L"UNC\\", 4) != 0;
}

HANDLE WINAPI HkCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                            DWORD disp, DWORD flags, HANDLE tmpl) {
  if (!IsDevicePath(name)) return oCreateFileW(name, access, share, sa, disp, flags, tmpl);
  const int64_t t0 = log::Qpc();
  HANDLE h = oCreateFileW(name, access, share, sa, disp, flags, tmpl);
  const DWORD err = GetLastError();
  DIAG_FINISH(sCreateFileDevice, t0, false, _ReturnAddress(), "%ls -> %s", name,
              h == INVALID_HANDLE_VALUE ? "FALLÓ" : "ok");
  SetLastError(err);
  return h;
}

// ---------------------------------------------------------------------------
// Vigilancia de DLLs: hookear al cargarse, deshookear al descargarse
// ---------------------------------------------------------------------------

struct HookSpec {
  const char* proc;  // nullptr => por ordinal
  WORD ordinal;
  void* detour;
  void** orig;
  Stat** stat;
};

struct Watch {
  const wchar_t* dll;
  std::vector<HookSpec> specs;
  void* base = nullptr;
  std::vector<void*> targets;
};

std::vector<Watch> g_watches;
SRWLOCK g_watchLock = SRWLOCK_INIT;

template <int M>
void AddXInputWatch() {
  using X = Xi<M>;
  g_watches.push_back(Watch{
      kXInputDlls[M],
      {
          {"XInputGetState", 0, reinterpret_cast<void*>(&X::Get), reinterpret_cast<void**>(&X::oGet), &X::sGet},
          {nullptr, 100, reinterpret_cast<void*>(&X::GetEx), reinterpret_cast<void**>(&X::oGetEx), &X::sGetEx},
          {"XInputSetState", 0, reinterpret_cast<void*>(&X::Set), reinterpret_cast<void**>(&X::oSet), &X::sSet},
          {"XInputGetCapabilities", 0, reinterpret_cast<void*>(&X::Caps), reinterpret_cast<void**>(&X::oCaps), &X::sCaps},
      }});
}

void BuildWatches() {
  AddXInputWatch<0>();
  AddXInputWatch<1>();
  AddXInputWatch<2>();
  AddXInputWatch<3>();
  AddXInputWatch<4>();
  g_watches.push_back(Watch{L"setupapi.dll",
                            {{"SetupDiGetClassDevsW", 0, reinterpret_cast<void*>(&HkSetupDiGetClassDevsW),
                              reinterpret_cast<void**>(&oSetupDiGetClassDevsW), &sSetupDiGetClassDevsW}}});
  g_watches.push_back(Watch{L"cfgmgr32.dll",
                            {{"CM_Get_Device_Interface_ListW", 0, reinterpret_cast<void*>(&HkCMGetDeviceInterfaceListW),
                              reinterpret_cast<void**>(&oCMGetDeviceInterfaceListW), &sCMGetDeviceInterfaceListW}}});
  g_watches.push_back(Watch{L"hid.dll",
                            {{"HidD_GetAttributes", 0, reinterpret_cast<void*>(&HkHidDGetAttributes),
                              reinterpret_cast<void**>(&oHidDGetAttributes), &sHidDGetAttributes}}});
  g_watches.push_back(Watch{L"kernelbase.dll",
                            {{"CreateFileW", 0, reinterpret_cast<void*>(&HkCreateFileW),
                              reinterpret_cast<void**>(&oCreateFileW), &sCreateFileDevice}}});
}

void HookWatch(Watch& w, HMODULE m) {
  if (w.base == m) return;
  w.base = m;
  w.targets.clear();
  std::string done;
  for (auto& s : w.specs) {
    FARPROC p = s.proc ? GetProcAddress(m, s.proc) : GetProcAddress(m, MAKEINTRESOURCEA(s.ordinal));
    if (!p) continue;
    char label[72];
    if (s.proc)
      snprintf(label, sizeof label, "%ls!%s", w.dll, s.proc);
    else
      snprintf(label, sizeof label, "%ls!#%u", w.dll, s.ordinal);
    if (!*s.stat) {
      // CreateFileW solo mide aperturas de dispositivos: que el nombre lo diga.
      *s.stat = (s.detour == reinterpret_cast<void*>(&HkCreateFileW))
                    ? NewStat("CreateFileW(dispositivo)")
                    : NewStat("%s", label);
    }
    void* target = reinterpret_cast<void*>(p);
    if (HookTarget(target, s.detour, s.orig, label)) {
      w.targets.push_back(target);
      done += done.empty() ? "" : ", ";
      done += s.proc ? s.proc : "#ordinal";
    }
  }
  log::Write("diag: %ls en %p -> hooks: %s", w.dll, static_cast<void*>(m),
             done.empty() ? "(ninguno)" : done.c_str());
}

void UnhookWatch(Watch& w) {
  for (void* t : w.targets) {
    MH_DisableHook(t);
    MH_RemoveHook(t);
  }
  w.targets.clear();
  w.base = nullptr;
}

struct UStr {
  USHORT Length;
  USHORT MaximumLength;
  PWSTR Buffer;
};
struct LdrNotificationData {
  ULONG Flags;
  const UStr* FullDllName;
  const UStr* BaseDllName;
  PVOID DllBase;
  ULONG SizeOfImage;
};
using LdrDllNotification_t = VOID(CALLBACK*)(ULONG, const LdrNotificationData*, PVOID);
using LdrRegisterDllNotification_t = LONG(NTAPI*)(ULONG, LdrDllNotification_t, PVOID, PVOID*);
constexpr ULONG kLdrLoaded = 1;
constexpr ULONG kLdrUnloaded = 2;

bool NameIs(const UStr* s, const wchar_t* name) {
  const size_t len = wcslen(name);
  return s && s->Buffer && s->Length / sizeof(wchar_t) == len && _wcsnicmp(s->Buffer, name, len) == 0;
}

VOID CALLBACK OnDllNotification(ULONG reason, const LdrNotificationData* d, PVOID) {
  if (!d || !d->BaseDllName) return;
  const int len = d->BaseDllName->Length / static_cast<int>(sizeof(wchar_t));
  if (reason == kLdrLoaded)
    log::Write("DLL cargada: %.*ls en %p", len, d->BaseDllName->Buffer, d->DllBase);
  else if (reason == kLdrUnloaded)
    log::Write("DLL descargada: %.*ls", len, d->BaseDllName->Buffer);

  AcquireSRWLockExclusive(&g_watchLock);
  for (auto& w : g_watches) {
    if (!NameIs(d->BaseDllName, w.dll)) continue;
    if (reason == kLdrLoaded)
      HookWatch(w, static_cast<HMODULE>(d->DllBase));
    else if (reason == kLdrUnloaded && w.base == d->DllBase)
      UnhookWatch(w);
  }
  ReleaseSRWLockExclusive(&g_watchLock);
}

void StartWatching() {
  BuildWatches();
  auto reg = reinterpret_cast<LdrRegisterDllNotification_t>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrRegisterDllNotification"));
  PVOID cookie = nullptr;
  if (!reg || reg(0, &OnDllNotification, nullptr, &cookie) != 0)
    log::Write("diag: LdrRegisterDllNotification no disponible; solo DLLs ya cargadas");

  AcquireSRWLockExclusive(&g_watchLock);
  for (auto& w : g_watches) {
    if (HMODULE m = GetModuleHandleW(w.dll)) HookWatch(w, m);
  }
  ReleaseSRWLockExclusive(&g_watchLock);
}

// ---------------------------------------------------------------------------
// DirectInput 8
// ---------------------------------------------------------------------------

using DI8CreateDevice_t = HRESULT(STDMETHODCALLTYPE*)(void*, REFGUID, void**, IUnknown*);
using DI8EnumDevices_t = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, void*, void*, DWORD);
using DI8GetDeviceStatus_t = HRESULT(STDMETHODCALLTYPE*)(void*, REFGUID);
using DevNoArg_t = HRESULT(STDMETHODCALLTYPE*)(void*);
using DevGetDeviceState_t = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, void*);
using DevGetDeviceData_t = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, void*, DWORD*, DWORD);

void GuidToString(REFGUID g, char* out, size_t cap) {
  snprintf(out, cap, "{%08lX-%04hX-%04hX-%02X%02X-%02X%02X%02X%02X%02X%02X}", g.Data1, g.Data2,
           g.Data3, g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5],
           g.Data4[6], g.Data4[7]);
}

void DeviceName(REFGUID g, char* out, size_t cap) {
  if (IsEqualGUID(g, GUID_SysKeyboard)) {
    snprintf(out, cap, "Teclado");
  } else if (IsEqualGUID(g, GUID_SysMouse)) {
    snprintf(out, cap, "Ratón");
  } else {
    char s[48];
    GuidToString(g, s, sizeof s);
    snprintf(out, cap, "Dispositivo %s", s);
  }
}

SRWLOCK g_devLock = SRWLOCK_INIT;
std::unordered_map<void*, std::string> g_devNames;

std::string NameOfDevice(void* dev) {
  AcquireSRWLockShared(&g_devLock);
  auto it = g_devNames.find(dev);
  std::string r = it != g_devNames.end() ? it->second : std::string("?");
  ReleaseSRWLockShared(&g_devLock);
  return r;
}

const char* DiResult(HRESULT hr) {
  switch (hr) {
    case DI_OK: return "DI_OK";
    case DI_NOEFFECT: return "DI_NOEFFECT";
    case DIERR_INPUTLOST: return "DIERR_INPUTLOST";
    case DIERR_NOTACQUIRED: return "DIERR_NOTACQUIRED";
    case DIERR_OTHERAPPHASPRIO: return "DIERR_OTHERAPPHASPRIO";
    case DIERR_DEVICENOTREG: return "DIERR_DEVICENOTREG";
    case DIERR_UNPLUGGED: return "DIERR_UNPLUGGED";
    default: return "otro";
  }
}

// Una plantilla por vtable distinta de dispositivo.
template <int S>
struct Dev {
  static inline DevNoArg_t oAcquire = nullptr, oPoll = nullptr;
  static inline DevGetDeviceState_t oGetState = nullptr;
  static inline DevGetDeviceData_t oGetData = nullptr;
  static inline Stat *sAcquire = nullptr, *sPoll = nullptr, *sGetState = nullptr, *sGetData = nullptr;

  static HRESULT STDMETHODCALLTYPE Acquire(void* self) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oAcquire(self);
    DIAG_FINISH(sAcquire, t0, false, _ReturnAddress(), "%s -> %s", NameOfDevice(self).c_str(), DiResult(hr));
    return hr;
  }
  static HRESULT STDMETHODCALLTYPE Poll(void* self) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oPoll(self);
    DIAG_FINISH(sPoll, t0, false, _ReturnAddress(), "%s -> %s", NameOfDevice(self).c_str(), DiResult(hr));
    return hr;
  }
  static HRESULT STDMETHODCALLTYPE GetState(void* self, DWORD size, void* data) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oGetState(self, size, data);
    DIAG_FINISH(sGetState, t0, false, _ReturnAddress(), "%s -> %s", NameOfDevice(self).c_str(), DiResult(hr));
    if (g_menu.diState) g_menu.diState(hr, size, data);
    return hr;
  }
  static HRESULT STDMETHODCALLTYPE GetData(void* self, DWORD size, void* data, DWORD* n, DWORD fl) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oGetData(self, size, data, n, fl);
    DIAG_FINISH(sGetData, t0, false, _ReturnAddress(), "%s -> %s", NameOfDevice(self).c_str(), DiResult(hr));
    if (g_menu.diData) g_menu.diData(hr, n);
    return hr;
  }

  static void Install(void** vt, const char* firstDevice) {
    sAcquire = NewStat("DIDevice[%d]::Acquire", S);
    sGetState = NewStat("DIDevice[%d]::GetDeviceState", S);
    sGetData = NewStat("DIDevice[%d]::GetDeviceData", S);
    sPoll = NewStat("DIDevice[%d]::Poll", S);
    HookTarget(vt[7], reinterpret_cast<void*>(&Acquire), reinterpret_cast<void**>(&oAcquire), "IDirectInputDevice8::Acquire");
    HookTarget(vt[9], reinterpret_cast<void*>(&GetState), reinterpret_cast<void**>(&oGetState), "IDirectInputDevice8::GetDeviceState");
    HookTarget(vt[10], reinterpret_cast<void*>(&GetData), reinterpret_cast<void**>(&oGetData), "IDirectInputDevice8::GetDeviceData");
    HookTarget(vt[25], reinterpret_cast<void*>(&Poll), reinterpret_cast<void**>(&oPoll), "IDirectInputDevice8::Poll");
    log::Write("diag: vtable de dispositivo DirectInput %p -> DIDevice[%d] (primer dispositivo: %s)",
               static_cast<void*>(vt), S, firstDevice);
  }
};

void* g_devVtables[4] = {};

void HookDevice(void* dev, const char* name) {
  void** vt = *static_cast<void***>(dev);
  int slot = -1;
  AcquireSRWLockExclusive(&g_devLock);
  g_devNames[dev] = name;
  for (int i = 0; i < 4; ++i) {
    if (g_devVtables[i] == vt) {
      ReleaseSRWLockExclusive(&g_devLock);
      return;
    }
    if (!g_devVtables[i]) {
      g_devVtables[i] = vt;
      slot = i;
      break;
    }
  }
  ReleaseSRWLockExclusive(&g_devLock);
  switch (slot) {
    case 0: Dev<0>::Install(vt, name); break;
    case 1: Dev<1>::Install(vt, name); break;
    case 2: Dev<2>::Install(vt, name); break;
    case 3: Dev<3>::Install(vt, name); break;
    default: log::Write("diag: sin ranuras libres para la vtable de %s", name); break;
  }
}

// >0 mientras estamos dentro de EnumDevices: dinput8 crea ahí un dispositivo
// temporal por cada HID; esos no se registran ni se loguean (salvo lentos).
thread_local int tl_enumDepth = 0;

struct EnumContext {
  BOOL(CALLBACK* cb)(const void*, void*);
  void* ref;
  int devices;
  int64_t callbackTicks;
};

BOOL CALLBACK EnumThunk(const void* inst, void* p) {
  auto* c = static_cast<EnumContext*>(p);
  ++c->devices;
  const int64_t t0 = log::Qpc();
  const BOOL r = c->cb(inst, c->ref);
  c->callbackTicks += log::Qpc() - t0;
  return r;
}

// V = 0 (IDirectInput8A) o 1 (IDirectInput8W).
template <int V>
struct Di8 {
  static inline DI8CreateDevice_t oCreateDevice = nullptr;
  static inline DI8EnumDevices_t oEnumDevices = nullptr;
  static inline DI8GetDeviceStatus_t oGetDeviceStatus = nullptr;
  static inline Stat *sCreateDevice = nullptr, *sEnumDevices = nullptr, *sGetDeviceStatus = nullptr;
  static inline std::atomic<bool> installed{false};

  static HRESULT STDMETHODCALLTYPE CreateDevice(void* self, REFGUID g, void** dev, IUnknown* outer) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oCreateDevice(self, g, dev, outer);
    char name[96];
    DeviceName(g, name, sizeof name);
    const bool nested = tl_enumDepth > 0;
    DIAG_FINISH(sCreateDevice, t0, !nested, _ReturnAddress(), "%s%s -> hr=0x%08lX", name,
                nested ? " (interno de EnumDevices)" : "", hr);
    if (!nested && SUCCEEDED(hr) && dev && *dev) HookDevice(*dev, name);
    return hr;
  }

  static HRESULT STDMETHODCALLTYPE EnumDevices(void* self, DWORD type, void* cb, void* ref, DWORD flags) {
    EnumContext ctx{reinterpret_cast<BOOL(CALLBACK*)(const void*, void*)>(cb), ref, 0, 0};
    const bool always = sEnumDevices && sEnumDevices->count.load() < 50;
    const int64_t t0 = log::Qpc();
    ++tl_enumDepth;
    const HRESULT hr = cb ? oEnumDevices(self, type, reinterpret_cast<void*>(&EnumThunk), &ctx, flags)
                          : oEnumDevices(self, type, cb, ref, flags);
    --tl_enumDepth;
    DIAG_FINISH(sEnumDevices, t0, always, _ReturnAddress(),
                "tipo 0x%lX flags 0x%lX -> %d dispositivo(s), %.3f ms dentro del callback del juego, hr=0x%08lX",
                type, flags, ctx.devices, log::QpcToMs(ctx.callbackTicks), hr);
    return hr;
  }

  static HRESULT STDMETHODCALLTYPE GetDeviceStatus(void* self, REFGUID g) {
    const int64_t t0 = log::Qpc();
    const HRESULT hr = oGetDeviceStatus(self, g);
    char name[96];
    DeviceName(g, name, sizeof name);
    DIAG_FINISH(sGetDeviceStatus, t0, false, _ReturnAddress(), "%s -> hr=0x%08lX", name, hr);
    return hr;
  }

  static void Install(void* di) {
    if (installed.exchange(true)) return;
    void** vt = *static_cast<void***>(di);
    const char* suffix = V ? "W" : "A";
    sCreateDevice = NewStat("IDirectInput8%s::CreateDevice", suffix);
    sEnumDevices = NewStat("IDirectInput8%s::EnumDevices", suffix);
    sGetDeviceStatus = NewStat("IDirectInput8%s::GetDeviceStatus", suffix);
    HookTarget(vt[3], reinterpret_cast<void*>(&CreateDevice), reinterpret_cast<void**>(&oCreateDevice), "IDirectInput8::CreateDevice");
    HookTarget(vt[4], reinterpret_cast<void*>(&EnumDevices), reinterpret_cast<void**>(&oEnumDevices), "IDirectInput8::EnumDevices");
    HookTarget(vt[5], reinterpret_cast<void*>(&GetDeviceStatus), reinterpret_cast<void**>(&oGetDeviceStatus), "IDirectInput8::GetDeviceStatus");
    log::Write("diag: hooks instalados en IDirectInput8%s (vtable %p)", suffix, static_cast<void*>(vt));
  }
};

// ---------------------------------------------------------------------------
// Present: duración de frames
// ---------------------------------------------------------------------------

using Present_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1_t = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
Present_t oPresent = nullptr;
Present1_t oPresent1 = nullptr;
thread_local bool tl_inPresent = false;

std::atomic<int64_t> g_lastPresent{0};
std::atomic<uint64_t> g_frames{0}, g_frameTotalUs{0}, g_frameMaxUs{0}, g_hitches{0};
std::atomic<int> g_lastSyncInterval{-1};

void OnFrame(UINT sync, UINT flags, const char* via) {
  if (flags & DXGI_PRESENT_TEST) return;
  const int64_t now = log::Qpc();
  const DWORD tid = GetCurrentThreadId();
  if (g_renderTid.exchange(tid) != tid) log::Write("diag: hilo de render = T%05lu (%s)", tid, via);
  if (g_lastSyncInterval.exchange(static_cast<int>(sync)) != static_cast<int>(sync))
    log::Write("diag: %s SyncInterval=%u flags=0x%X", via, sync, flags);

  const int64_t last = g_lastPresent.exchange(now);
  const uint32_t slowN = g_slowSinceFrame.exchange(0);
  const uint64_t slowUs = g_slowUsSinceFrame.exchange(0);
  if (!last) return;
  const double ms = log::QpcToMs(now - last);
  const auto us = static_cast<uint64_t>(ms * 1000.0);
  g_frames.fetch_add(1, std::memory_order_relaxed);
  g_frameTotalUs.fetch_add(us, std::memory_order_relaxed);
  AtomicMax(g_frameMaxUs, us);
  if (ms >= g_cfg.hitchMs) {
    g_hitches.fetch_add(1, std::memory_order_relaxed);
    log::Write("HITCH frame de %.1f ms | llamadas lentas desde el frame anterior: %u (%.2f ms en total)",
               ms, slowN, static_cast<double>(slowUs) / 1000.0);
  }
}

HRESULT STDMETHODCALLTYPE HkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
  if (tl_inPresent) return oPresent(sc, sync, flags);
  tl_inPresent = true;
  OnFrame(sync, flags, "Present");
  if (g_menu.present && !(flags & DXGI_PRESENT_TEST)) g_menu.present(sc);
  const HRESULT hr = oPresent(sc, sync, flags);
  tl_inPresent = false;
  return hr;
}

HRESULT STDMETHODCALLTYPE HkPresent1(IDXGISwapChain1* sc, UINT sync, UINT flags,
                                     const DXGI_PRESENT_PARAMETERS* p) {
  if (tl_inPresent) return oPresent1(sc, sync, flags, p);
  tl_inPresent = true;
  OnFrame(sync, flags, "Present1");
  if (g_menu.present && !(flags & DXGI_PRESENT_TEST)) g_menu.present(sc);
  const HRESULT hr = oPresent1(sc, sync, flags, p);
  tl_inPresent = false;
  return hr;
}

// Crea un swapchain de juguete para sacar las direcciones de Present/Present1
// (todas las instancias comparten la vtable de dxgi).
void HookPresent() {
  HMODULE d3d11 = LoadLibraryW(L"d3d11.dll");
  auto create = d3d11 ? reinterpret_cast<PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN>(
                            GetProcAddress(d3d11, "D3D11CreateDeviceAndSwapChain"))
                      : nullptr;
  if (!create) {
    log::Write("diag: D3D11CreateDeviceAndSwapChain no disponible; sin medición de frames");
    return;
  }
  HINSTANCE self = nullptr;
  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                     reinterpret_cast<LPCWSTR>(&HookPresent), &self);
  WNDCLASSEXW wc{sizeof wc};
  wc.lpfnWndProc = DefWindowProcW;
  wc.hInstance = self;
  wc.lpszClassName = L"BarrelLoaderDummy";
  RegisterClassExW(&wc);
  HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr,
                              nullptr, self, nullptr);

  DXGI_SWAP_CHAIN_DESC sd{};
  sd.BufferCount = 1;
  sd.BufferDesc.Width = 64;
  sd.BufferDesc.Height = 64;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = hwnd;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  IDXGISwapChain* sc = nullptr;
  ID3D11Device* dev = nullptr;
  ID3D11DeviceContext* ctx = nullptr;
  HRESULT hr = E_FAIL;
  for (D3D_DRIVER_TYPE type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
    hr = create(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
    if (SUCCEEDED(hr)) break;
  }
  if (SUCCEEDED(hr) && sc) {
    void** vt = *reinterpret_cast<void***>(sc);
    HookTarget(vt[8], reinterpret_cast<void*>(&HkPresent), reinterpret_cast<void**>(&oPresent), "IDXGISwapChain::Present");
    IDXGISwapChain1* sc1 = nullptr;
    if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
      void** vt1 = *reinterpret_cast<void***>(sc1);
      HookTarget(vt1[22], reinterpret_cast<void*>(&HkPresent1), reinterpret_cast<void**>(&oPresent1), "IDXGISwapChain1::Present1");
      sc1->Release();
    }
    log::Write("diag: Present hookeado (vtable %p)", static_cast<void*>(vt));
  } else {
    log::Write("diag: no se pudo crear el swapchain de prueba (hr=0x%08lX); sin medición de frames", hr);
  }
  if (ctx) ctx->Release();
  if (dev) dev->Release();
  if (sc) sc->Release();
  if (hwnd) DestroyWindow(hwnd);
  UnregisterClassW(wc.lpszClassName, self);
}

// ---------------------------------------------------------------------------
// Resumen periódico
// ---------------------------------------------------------------------------

DWORD WINAPI SummaryThread(void*) {
  for (;;) {
    Sleep(static_cast<DWORD>(g_cfg.summarySeconds) * 1000);
    const uint64_t frames = g_frames.exchange(0);
    const uint64_t totalUs = g_frameTotalUs.exchange(0);
    const uint64_t maxUs = g_frameMaxUs.exchange(0);
    const uint64_t hitches = g_hitches.exchange(0);
    log::Write("--- resumen %d s: frames=%llu prom=%.2f ms máx=%.2f ms hitches(>=%.0f ms)=%llu",
               g_cfg.summarySeconds, frames, frames ? totalUs / 1000.0 / frames : 0.0, maxUs / 1000.0,
               g_cfg.hitchMs, hitches);
    const int n = g_numStats.load();
    for (int i = 0; i < n && i < kMaxStats; ++i) {
      Stat& s = g_stats[i];
      const uint64_t count = s.count.load(), slow = s.slow.load(), tot = s.totalUs.load();
      const uint64_t dn = count - s.prevCount, ds = slow - s.prevSlow, dt = tot - s.prevTotalUs;
      const uint64_t mx = s.maxUs.exchange(0);
      s.prevCount = count;
      s.prevSlow = slow;
      s.prevTotalUs = tot;
      if (!dn) continue;
      log::Write("    %-38s n=%7llu prom=%7.3f ms máx=%8.3f ms lentas=%llu", s.name, dn,
                 dt / 1000.0 / dn, mx / 1000.0, ds);
    }
  }
}

// Engancha IDirectInput8A/W ya desde el inicio, antes de cargar plugins. Si
// no, el diagnóstico los engancharía cuando el juego crea DirectInput, y eso
// puede chocar con un plugin que esté enganchando la misma función en otro
// hilo. Así el orden siempre es: plugin -> diagnóstico -> dinput8.
void HookDirectInputEarly() {
  HMODULE real = GetModuleHandleW(proxy::RealPath());
  auto create = real ? reinterpret_cast<decltype(&::DirectInput8Create)>(GetProcAddress(real, "DirectInput8Create"))
                     : nullptr;
  if (!create) {
    log::Write("diag: no se encontró DirectInput8Create real; DirectInput se engancha cuando el juego lo cree");
    return;
  }
  const double t0 = log::NowMs();
  void* di = nullptr;
  if (SUCCEEDED(create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8A, &di, nullptr)) && di) {
    Di8<0>::Install(di);
    static_cast<IUnknown*>(di)->Release();
  }
  di = nullptr;
  if (SUCCEEDED(create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8W, &di, nullptr)) && di) {
    Di8<1>::Install(di);
    static_cast<IUnknown*>(di)->Release();
  }
  log::Write("diag: DirectInput enganchado al inicio (%.1f ms)", log::NowMs() - t0);
}

}  // namespace

bool Enabled() { return g_on.load(std::memory_order_relaxed); }

void SetMenuHooks(const MenuHooks& h) {
  if (h.present) g_menu.present = h.present;
  if (h.xinput) g_menu.xinput = h.xinput;
  if (h.diState) g_menu.diState = h.diState;
  if (h.diData) g_menu.diData = h.diData;
}

void Start(const Config& cfg) {
  g_cfg = cfg;
  for (auto& dll : g_xiLast)
    for (auto& v : dll) v = kUnknown;
  g_on = true;
  log::Write("diag: ACTIVADO (lenta >= %.2f ms, hitch >= %.1f ms, resumen cada %d s)", cfg.slowCallMs,
             cfg.hitchMs, cfg.summarySeconds);
  StartWatching();
  HookDirectInputEarly();
  HookPresent();
  if (HANDLE t = CreateThread(nullptr, 0, &SummaryThread, nullptr, 0, nullptr)) CloseHandle(t);
}

HRESULT DirectInput8Create(DirectInput8Create_t real, void* caller, HINSTANCE hinst, DWORD version,
                           REFIID riid, LPVOID* out, LPUNKNOWN outer) {
  static Stat* s = NewStat("dinput8!DirectInput8Create");
  const int64_t t0 = log::Qpc();
  const HRESULT hr = real(hinst, version, riid, out, outer);
  const bool wide = IsEqualIID(riid, IID_IDirectInput8W);
  const bool ansi = IsEqualIID(riid, IID_IDirectInput8A);
  DIAG_FINISH(s, t0, true, caller, "versión 0x%04lX %s -> hr=0x%08lX", version,
              wide ? "IDirectInput8W" : ansi ? "IDirectInput8A" : "otra interfaz", hr);
  if (SUCCEEDED(hr) && out && *out) {
    if (wide) Di8<1>::Install(*out);
    if (ansi) Di8<0>::Install(*out);
  }
  return hr;
}

}  // namespace barrel::diag
