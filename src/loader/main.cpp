// Barrel Loader — arranque.
//
// DllMain solo prepara un "gatillo": redirige en la IAT del exe varias
// funciones que el CRT llama al arrancar (GetCommandLineA/W, GetStartupInfoA/W,
// GetSystemTimeAsFileTime). La primera que se llame dispara Init() y restaura
// la IAT. Ahí ya no hay loader lock y, en el exe de Steam, SteamStub ya
// descifró .text, así que los plugins pueden escanear patrones.
// (Ojo: __security_init_cookie no sirve sola; Windows ya inicializa la cookie
// del exe y el CRT se salta la llamada.) Si no hay ninguna, se hookea el
// entry point.
#include <windows.h>
#include <shlwapi.h>

#include <MinHook.h>

#include <string>

#include "barrel.h"
#include "config.h"
#include "crash.h"
#include "diag.h"
#include "game.h"
#include "log.h"
#include "mods.h"
#include "options.h"
#include "plugins.h"
#include "proxy.h"
#include "render.h"
#include "ui.h"

namespace barrel {
namespace {

using EntryPoint_t = DWORD(WINAPI*)(void*);

INIT_ONCE g_initOnce = INIT_ONCE_STATIC_INIT;
const char* g_trigger = "?";
EntryPoint_t g_origEntryPoint = nullptr;

struct Trigger {
  const char* name;
  void* detour;
  void** slot = nullptr;
  void* real = nullptr;
};
Trigger g_triggers[5];  // se llena en InstallTrigger

template <typename T>
T Real(int i) {
  return reinterpret_cast<T>(g_triggers[i].real);
}

std::wstring g_exePath;
std::wstring g_exeDir;  // con '\' final
Config g_config;
BarrelAPI g_api{};

bool IsMenuOpenForPlugins() { return ui::IsOpen(); }

void LogForPlugins(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  log::WritePluginV(fmt, ap);
  va_end(ap);
}

IMAGE_NT_HEADERS* NtHeaders(HMODULE m) {
  auto base = reinterpret_cast<BYTE*>(m);
  auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
  return reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
}

// Busca en la IAT de `m` la ranura que apunta a `target`.
void** FindIatSlot(HMODULE m, void* target) {
  auto base = reinterpret_cast<BYTE*>(m);
  const auto& dir = NtHeaders(m)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (!dir.VirtualAddress || !target) return nullptr;
  for (auto d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
    for (auto t = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk); t->u1.Function; ++t) {
      if (reinterpret_cast<void*>(t->u1.Function) == target)
        return reinterpret_cast<void**>(&t->u1.Function);
    }
  }
  return nullptr;
}

void WritePointer(void** slot, void* value) {
  DWORD old;
  if (VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
  }
}

std::wstring ModuleDir(const std::wstring& path) {
  const size_t p = path.find_last_of(L"\\/");
  return p == std::wstring::npos ? std::wstring() : path.substr(0, p + 1);
}

void LogHeader() {
  SYSTEMTIME st;
  GetLocalTime(&st);
  log::Raw("Barrel Loader v%s (compilado %s %s)", BARREL_VERSION, __DATE__, __TIME__);
  log::Raw("Inicio: %04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour,
           st.wMinute, st.wSecond);
  log::Raw("Exe: %ls", g_exePath.c_str());

  const auto nt = NtHeaders(GetModuleHandleW(nullptr));
  log::Raw("Exe PE: TimeDateStamp=0x%08lX SizeOfImage=0x%lX EntryPoint=+0x%lX",
           nt->FileHeader.TimeDateStamp, nt->OptionalHeader.SizeOfImage,
           nt->OptionalHeader.AddressOfEntryPoint);

  using RtlGetVersion_t = LONG(WINAPI*)(OSVERSIONINFOW*);
  auto rtlGetVersion = reinterpret_cast<RtlGetVersion_t>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
  OSVERSIONINFOW os{sizeof os};
  // Windows 11 sigue reportando 10.0; se distingue por build >= 22000.
  if (rtlGetVersion && rtlGetVersion(&os) == 0)
    log::Raw("Windows %s (%lu.%lu build %lu)",
             os.dwMajorVersion != 10 ? "?" : os.dwBuildNumber >= 22000 ? "11" : "10",
             os.dwMajorVersion, os.dwMinorVersion, os.dwBuildNumber);
  log::Raw("Gatillo de inicio: %s", g_trigger);
  log::Raw("----------------------------------------------------------------");
}

void Init() {
  wchar_t buf[MAX_PATH * 2];
  GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
  g_exePath = buf;
  g_exeDir = ModuleDir(g_exePath);
  const std::wstring exeName = g_exePath.substr(g_exeDir.size());

  // Las herramientas que vienen con el juego (*_Env.exe importa DINPUT8) solo
  // usan el proxy: ni diagnóstico ni plugins, y su propio log.
  const bool isTool = StrStrIW(exeName.c_str(), L"_Env.exe") || StrStrIW(exeName.c_str(), L"Launcher");
  if (isTool) {
    log::Open((g_exeDir + L"BarrelLoader_" + exeName.substr(0, exeName.size() - 4) + L".log").c_str());
    LogHeader();
    log::Write("herramienta del juego, no el juego: solo proxy (sin diagnóstico ni plugins)");
    proxy::EnsureLoaded();
    return;
  }

  log::Open((g_exeDir + L"BarrelLoader.log").c_str());
  LogHeader();
  const double t0 = log::NowMs();
  game::Detect();

  g_config = LoadConfig(g_exeDir + L"BarrelLoader.ini");
  log::Write("config: LoadPlugins=%d Diagnostics=%d SlowCallMs=%.2f HitchMs=%.1f SummarySeconds=%d",
             g_config.loadPlugins, g_config.diagnostics, g_config.slowCallMs, g_config.hitchMs,
             g_config.summarySeconds);

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED)
    log::Write("MinHook: MH_Initialize falló (%s)", MH_StatusToString(mh));

  crash::Install(g_exeDir, g_exeDir + L"BarrelLoader.ini");

  if (proxy::EnsureLoaded())
    log::Write("proxy: dinput8 real cargada desde %ls", proxy::RealPath());
  else
    log::Write("proxy: ERROR, no se pudo cargar %ls (error %lu)", proxy::RealPath(), GetLastError());

  if (g_config.diagnostics) diag::Start(g_config);

  g_api.size = sizeof g_api;
  g_api.version = BARREL_API_VERSION;
  g_api.Log = &LogForPlugins;
  g_api.NowMs = &log::NowMs;
  g_api.gameDir = g_exeDir.c_str();
  g_api.exePath = g_exePath.c_str();
  g_api.diagnostics = g_config.diagnostics;
  g_api.AddOption = &options::Add;
  g_api.SetOptionValue = &options::SetValue;
  g_api.IsMenuOpen = &IsMenuOpenForPlugins;
  g_api.SetPluginDescription = &options::SetDescription;
  g_api.game = game::Id();
  g_api.gameName = game::Name();
  g_api.userDir = game::UserDir().c_str();
  g_api.SetOptionNote = &options::SetNote;
  g_api.SetOptionEnabled = &options::SetEnabled;
  g_api.SetOptionDescription = &options::SetOptionDescription;
  g_api.AddItemPage = &ui::AddItemPage;
  g_api.SetTextIcons = &render::SetTextIcons;
  g_api.SetModEnabled = &mods::SetEnabled;

  // Menú de mods (antes de los plugins: ellos registran sus opciones al iniciar).
  const std::wstring ini = g_exeDir + L"BarrelLoader.ini";
  options::Init(ini);
  if (game::Id() == BARREL_GAME_UNKNOWN) {
    log::Write("menú: apagado (no sé de qué juego leer las texturas)");
  } else if (game::Id() == BARREL_GAME_SOPHIE2 || game::Id() == BARREL_GAME_RYZA2) {
    // Sus PAK y su UI son otros (A23/A22) y todavía no hay piel para el menú.
    log::Write("menú: todavía no está hecho para %s; apagado", game::Name());
  } else if (GetPrivateProfileIntW(L"Menu", L"Enabled", 1, ini.c_str())) {
    game::Find();
    ui::Init(g_exeDir, ini);
  } else {
    log::Write("menú: desactivado en el ini ([Menu] Enabled=0)");
  }

  // Barrel Mods (archivos sueltos sobre los PAK), antes de los plugins.
  mods::Init(g_exeDir, ini);

  // Barrel Plugins: barrel\plugins\. La carpeta vieja plugins\ sigue
  // sirviendo para las instalaciones de antes (lo repetido se salta).
  if (g_config.loadPlugins) {
    const std::wstring dir = g_exeDir + L"barrel\\plugins";
    const std::wstring old = g_exeDir + L"plugins";
    const bool hasNew = GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES;
    const bool hasOld = GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES;
    if (hasNew || !hasOld) plugins::LoadAll(dir, &g_api);
    if (hasOld) {
      log::Write("plugins: también hay plugins\\ (la carpeta de antes); muévelos a barrel\\plugins\\");
      plugins::LoadAll(old, &g_api);
    }
  } else {
    log::Write("plugins: desactivados en el ini");
  }
  // Los interruptores de los mods, ya sabiendo cuáles tomó un plugin.
  mods::AddSwitches();

  log::Write("init listo en %.2f ms", log::NowMs() - t0);
}

BOOL CALLBACK InitOnceCallback(PINIT_ONCE, PVOID, PVOID*) {
  Init();
  return TRUE;
}

void RunInit(const char* trigger) {
  g_trigger = trigger;
  InitOnceExecuteOnce(&g_initOnce, InitOnceCallback, nullptr, nullptr);
  for (auto& t : g_triggers) {
    if (t.slot) WritePointer(t.slot, t.real);
  }
}

LPSTR WINAPI Hook_GetCommandLineA() {
  RunInit("IAT GetCommandLineA (arranque del CRT)");
  return Real<LPSTR(WINAPI*)()>(0)();
}
LPWSTR WINAPI Hook_GetCommandLineW() {
  RunInit("IAT GetCommandLineW (arranque del CRT)");
  return Real<LPWSTR(WINAPI*)()>(1)();
}
void WINAPI Hook_GetStartupInfoA(LPSTARTUPINFOA si) {
  RunInit("IAT GetStartupInfoA (arranque del CRT)");
  Real<void(WINAPI*)(LPSTARTUPINFOA)>(2)(si);
}
void WINAPI Hook_GetStartupInfoW(LPSTARTUPINFOW si) {
  RunInit("IAT GetStartupInfoW (arranque del CRT)");
  Real<void(WINAPI*)(LPSTARTUPINFOW)>(3)(si);
}
void WINAPI Hook_GetSystemTimeAsFileTime(LPFILETIME ft) {
  RunInit("IAT GetSystemTimeAsFileTime (arranque del CRT)");
  Real<void(WINAPI*)(LPFILETIME)>(4)(ft);
}

DWORD WINAPI Hook_EntryPoint(void* peb) {
  RunInit("entry point del exe (fallback)");
  return g_origEntryPoint(peb);
}

void InstallTrigger() {
  HMODULE exe = GetModuleHandleW(nullptr);
  HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
  g_triggers[0] = {"GetCommandLineA", reinterpret_cast<void*>(&Hook_GetCommandLineA)};
  g_triggers[1] = {"GetCommandLineW", reinterpret_cast<void*>(&Hook_GetCommandLineW)};
  g_triggers[2] = {"GetStartupInfoA", reinterpret_cast<void*>(&Hook_GetStartupInfoA)};
  g_triggers[3] = {"GetStartupInfoW", reinterpret_cast<void*>(&Hook_GetStartupInfoW)};
  g_triggers[4] = {"GetSystemTimeAsFileTime", reinterpret_cast<void*>(&Hook_GetSystemTimeAsFileTime)};

  // Primero resolver todas, luego parchear: si un hook se dispara a media
  // instalación, RunInit restaura solo las que ya tienen ranura.
  bool any = false;
  for (auto& t : g_triggers) {
    void* target = reinterpret_cast<void*>(GetProcAddress(k32, t.name));
    if (void** slot = FindIatSlot(exe, target)) {
      t.real = *slot;
      any = true;
      WritePointer(slot, t.detour);
      t.slot = slot;
    }
  }
  if (any) return;
  // Fallback: hookear el entry point del exe.
  void* ep = reinterpret_cast<BYTE*>(exe) + NtHeaders(exe)->OptionalHeader.AddressOfEntryPoint;
  if (MH_Initialize() == MH_OK && MH_CreateHook(ep, reinterpret_cast<void*>(&Hook_EntryPoint),
                                                reinterpret_cast<void**>(&g_origEntryPoint)) == MH_OK) {
    MH_EnableHook(ep);
  }
}

}  // namespace
}  // namespace barrel

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
  switch (reason) {
    case DLL_PROCESS_ATTACH:
      DisableThreadLibraryCalls(hinst);
      barrel::InstallTrigger();
      break;
    case DLL_PROCESS_DETACH:
      barrel::log::Write(reserved ? "proceso terminando" : "DLL descargada (FreeLibrary)");
      break;
    default:
      break;
  }
  return TRUE;
}
