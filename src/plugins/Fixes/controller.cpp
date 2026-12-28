// Arreglos del control: tirones sin control y controles que se prenden tarde.
// Va dentro de los Fixes de cada juego; sus claves siguen en [BarrelFix].
//
// Fix #1: tirones cada ~1 s sin control conectado.
//   Sin control, el hilo de input del juego llama
//   IDirectInput8::EnumDevices(DI8DEVCLASS_GAMECTRL, DIEDFL_ATTACHEDONLY) una
//   vez por segundo. dinput8 abre ahí cada dispositivo HID del sistema y tarda
//   70–130 ms, y el hilo de render se queda esperando ese frame.
//   Arreglo: un hilo propio hace la enumeración real y guarda el resultado;
//   el juego recibe la copia al instante. Para no romper la conexión en
//   caliente, el hilo vuelve a enumerar cuando Windows avisa que llegó o se
//   fue un dispositivo HID/XUSB (CM_Register_Notification).
//
//   Se engancha la función de dinput8 (no el exe), así que no depende de la
//   versión del juego. Solo se cachea esa combinación exacta de clase y flags;
//   todo lo demás pasa directo.
//
// Fix #2: el control conectado en caliente no responde (BetterJoy, DS4Windows…).
//   Mientras no hay control, el juego revisa XInput y luego DirectInput cada
//   segundo, y se queda con el primero que encuentre; después ya no vuelve a
//   revisar XInput. Al prender un control que un programa convierte en uno
//   virtual de Xbox (ViGEm), primero aparece el control "crudo" por DirectInput
//   y ~2 s después el virtual por XInput. El juego agarra el crudo, que ese
//   programa tiene acaparado y no manda nada útil, y el control nunca responde.
//   Pasa igual sin el fix #1. Arreglo: la caché espera a que pasen
//   ControllerSettleMs sin avisos de dispositivos antes de mostrar los cambios;
//   en ese tiempo el control virtual ya existe y el juego lo encuentra
//   primero por XInput, igual que cuando el control ya estaba prendido al
//   abrir el juego.
//   El virtual a veces tarda más que esa espera (visto: 4.2 s), y el juego no
//   suelta nunca el control que agarró. Si está instalado ViGEm y todavía no
//   hay ningún control de XInput, los crudos se le esconden al juego hasta que
//   aparezca el virtual, o hasta kHoldMs si nunca llega.
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <cfgmgr32.h>
#include <dinput.h>
#include <xinput.h>

#include <MinHook.h>

#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

#include "barrel.h"

namespace {

const BarrelAPI* g_api = nullptr;

#define LOG(...) g_api->Log(__VA_ARGS__)

// GUID_DEVINTERFACE_HID (hidclass.h) y la interfaz XUSB de los controles XInput.
constexpr GUID kHidInterface = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};
constexpr GUID kXusbInterface = {0xEC87F1E3, 0xC13B, 0x4100, {0xB5, 0xF7, 0x8B, 0x84, 0xD5, 0x42, 0x60, 0xCB}};

// El bus de ViGEm, el que usan BetterJoy y DS4Windows para su control virtual.
constexpr GUID kVigemInterface = {0x96E42B22, 0xF5E9, 0x42F8, {0xB0, 0x43, 0xED, 0x0F, 0x93, 0x2F, 0x01, 0x4F}};

constexpr DWORD kCachedType = DI8DEVCLASS_GAMECTRL;
constexpr DWORD kCachedFlags = DIEDFL_ATTACHEDONLY;

HANDLE g_changed = nullptr;  // evento: cambió algún dispositivo
DWORD g_settleMs = 3000;     // fix #2: silencio que se espera antes de actualizar

constexpr DWORD kHoldMs = 15000;   // fix #2: lo más que se esconde un control crudo
constexpr DWORD kTakenMs = 2500;   // el juego busca cada segundo: que alcance a tomar el virtual
std::atomic<bool> g_hold{false};   // el juego no ve ningún control por DirectInput

bool VigemInstalled() {
  ULONG n = 0;
  GUID g = kVigemInterface;
  // Una lista vacía mide 1 (el cero del final).
  return CM_Get_Device_Interface_List_SizeW(&n, &g, nullptr, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) == CR_SUCCESS && n > 1;
}

bool XInputConnected() {
  using GetState_t = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
  static const auto get = [] {
    HMODULE m = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? reinterpret_cast<GetState_t>(GetProcAddress(m, "XInputGetState")) : nullptr;
  }();
  XINPUT_STATE st;
  for (DWORD i = 0; get && i < XUSER_MAX_COUNT; ++i)
    if (get(i, &st) == ERROR_SUCCESS) return true;
  return false;
}

// Por punteros para poder fingirlos en tests/controller_test.cpp.
bool (*g_vigemInstalled)() = &VigemInstalled;
bool (*g_xinputConnected)() = &XInputConnected;

// En dinput8, EnumDevices de la versión A llama por dentro a la W. Nuestro
// hilo nunca debe recibir la caché (si no, al refrescar A después de conectar
// un control leería la copia vieja de W).
thread_local bool tl_bypassCache = false;

const char* ModuleOf(void* addr, char* buf, size_t cap) {
  HMODULE m = nullptr;
  if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          static_cast<LPCWSTR>(addr), &m)) {
    snprintf(buf, cap, "%p", addr);
    return buf;
  }
  wchar_t path[MAX_PATH];
  GetModuleFileNameW(m, path, MAX_PATH);
  const wchar_t* name = wcsrchr(path, L'\\');
  snprintf(buf, cap, "%ls+0x%llX", name ? name + 1 : path,
           static_cast<unsigned long long>(static_cast<BYTE*>(addr) - reinterpret_cast<BYTE*>(m)));
  return buf;
}

// Una instancia por variante (A = ANSI, que usa el juego; W por si acaso).
template <typename DI, typename Inst, typename Callback>
struct Variant {
  using EnumDevices_t = HRESULT(STDMETHODCALLTYPE*)(DI*, DWORD, Callback, LPVOID, DWORD);

  static inline const char* name = "";
  static inline DI* di = nullptr;  // nuestra propia instancia, solo para el hilo
  static inline EnumDevices_t orig = nullptr;
  static inline SRWLOCK lock = SRWLOCK_INIT;
  static inline std::vector<Inst> cache;
  static inline std::atomic<bool> ready{false};
  static inline std::atomic<bool> loggedFirstHit{false};
  static inline std::atomic<long> hits{0};

  static BOOL CALLBACK Collect(const Inst* inst, LPVOID ref) {
    static_cast<std::vector<Inst>*>(ref)->push_back(*inst);
    return DIENUM_CONTINUE;
  }

  static HRESULT STDMETHODCALLTYPE Hook(DI* self, DWORD type, Callback cb, LPVOID ref, DWORD flags) {
    if (tl_bypassCache || type != kCachedType || flags != kCachedFlags || !cb ||
        !ready.load(std::memory_order_acquire))
      return orig(self, type, cb, ref, flags);

    AcquireSRWLockShared(&lock);
    std::vector<Inst> copy;
    if (!g_hold.load()) copy = cache;
    ReleaseSRWLockShared(&lock);

    if (!loggedFirstHit.exchange(true)) {
      char from[160];
      LOG("Controller: EnumDevices%s(GAMECTRL) servido desde caché (%zu dispositivo(s)) [desde %s]", name,
          copy.size(), ModuleOf(_ReturnAddress(), from, sizeof from));
    }
    hits.fetch_add(1, std::memory_order_relaxed);

    // El callback va fuera del lock: el juego puede llamar CreateDevice ahí.
    for (const Inst& inst : copy) {
      if (cb(&inst, ref) == DIENUM_STOP) break;
    }
    return DI_OK;
  }

  // Crea nuestra instancia y engancha EnumDevices (vtable[4]).
  static bool Setup(decltype(&DirectInput8Create) create, REFIID iid, const char* label) {
    name = label;
    HRESULT hr = create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, iid, reinterpret_cast<void**>(&di), nullptr);
    if (FAILED(hr) || !di) {
      LOG("Controller: DirectInput8Create(%s) falló (hr=0x%08lX)", label, hr);
      return false;
    }
    void* target = (*reinterpret_cast<void***>(di))[4];
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(&Hook), reinterpret_cast<void**>(&orig));
    if (st == MH_OK) st = MH_EnableHook(target);
    if (st != MH_OK) {
      LOG("Controller: no se pudo enganchar IDirectInput8%s::EnumDevices (%s)", label, MH_StatusToString(st));
      return false;
    }
    return true;
  }

  static size_t Count() {
    AcquireSRWLockShared(&lock);
    const size_t n = cache.size();
    ReleaseSRWLockShared(&lock);
    return n;
  }

  static void Refresh(const char* why) {
    if (!di || !orig) return;
    std::vector<Inst> fresh;
    const double t0 = g_api->NowMs();
    const HRESULT hr = orig(di, kCachedType, &Collect, &fresh, kCachedFlags);
    const double ms = g_api->NowMs() - t0;
    if (FAILED(hr)) {
      LOG("Controller: enumeración %s falló (hr=0x%08lX), se deja la caché anterior", name, hr);
      return;
    }
    AcquireSRWLockExclusive(&lock);
    const size_t before = cache.size();
    const bool wasReady = ready.load();
    cache.swap(fresh);
    ReleaseSRWLockExclusive(&lock);
    ready.store(true, std::memory_order_release);
    if (!wasReady || before != cache.size())
      LOG("Controller: controles (%s): %zu -> %zu, enumerado en %.1f ms en segundo plano (%s)", name,
          wasReady ? before : 0, cache.size(), ms, why);
  }
};

using VarA = Variant<IDirectInput8A, DIDEVICEINSTANCEA, LPDIENUMDEVICESCALLBACKA>;
using VarW = Variant<IDirectInput8W, DIDEVICEINSTANCEW, LPDIENUMDEVICESCALLBACKW>;

DWORD CALLBACK OnDeviceChange(HCMNOTIFICATION, PVOID, CM_NOTIFY_ACTION action, PCM_NOTIFY_EVENT_DATA, DWORD) {
  if (action == CM_NOTIFY_ACTION_DEVICEINTERFACEARRIVAL || action == CM_NOTIFY_ACTION_DEVICEINTERFACEREMOVAL)
    SetEvent(g_changed);
  return ERROR_SUCCESS;
}

void RegisterNotify(const GUID& iface, const char* what) {
  CM_NOTIFY_FILTER f{};
  f.cbSize = sizeof f;
  f.FilterType = CM_NOTIFY_FILTER_TYPE_DEVICEINTERFACE;
  f.u.DeviceInterface.ClassGuid = iface;
  HCMNOTIFICATION h = nullptr;
  const CONFIGRET cr = CM_Register_Notification(&f, nullptr, &OnDeviceChange, &h);
  if (cr != CR_SUCCESS) LOG("Controller: no se pudo registrar el aviso de %s (CONFIGRET %lu)", what, cr);
}

void RefreshAll(const char* why) {
  VarA::Refresh(why);
  VarW::Refresh(why);
}

// Vuelve a enumerar y, si solo hay controles crudos que un programa quizá esté
// por convertir en uno virtual, se los esconde al juego mientras tanto.
void Update(const char* why) {
  const bool hold = g_vigemInstalled() && !g_xinputConnected();
  g_hold.store(hold);
  RefreshAll(why);
  if (!hold) return;
  if (VarA::Count() || VarW::Count()) {
    LOG("Controller: hay %zu control(es) sin XInput; se esconden hasta %lu ms por si llega el virtual (ViGEm)",
        VarA::Count(), kHoldMs);
    const ULONGLONG end = GetTickCount64() + kHoldMs;
    bool found = false;
    while (!(found = g_xinputConnected()) && GetTickCount64() < end) {
      if (WaitForSingleObject(g_changed, 250) == WAIT_OBJECT_0) {
        SetEvent(g_changed);  // cambió algo: vuelta completa, con los crudos todavía escondidos
        return;
      }
    }
    if (found) Sleep(kTakenMs);
    LOG("Controller: %s", found ? "llegó el control virtual (XInput)" : "no llegó ningún control virtual; el juego ya ve el que hay");
  }
  g_hold.store(false);
}

DWORD Loop() {
  for (;;) {
    WaitForSingleObject(g_changed, INFINITE);
    const double t0 = g_api->NowMs();
    // Fix #2: esperar g_settleMs sin avisos (cada aviso reinicia la espera).
    // Un control con programa intermedio genera avisos en dos tandas: el
    // control real y, ~2 s después, el virtual de Xbox.
    int events = 1;
    while (WaitForSingleObject(g_changed, g_settleMs) == WAIT_OBJECT_0) ++events;
    LOG("Controller: %d aviso(s) de dispositivos; estable tras %.0f ms", events, g_api->NowMs() - t0);
    Update("cambio de dispositivo");
    if (WaitForSingleObject(g_changed, 2000) == WAIT_OBJECT_0)
      SetEvent(g_changed);  // llegó otro aviso: vuelta completa
    else if (VarA::Count() || VarW::Count())
      RefreshAll("cambio de dispositivo, segunda pasada");
    else
      Update("cambio de dispositivo, segunda pasada");
  }
}

DWORD WINAPI Worker(LPVOID) {
  tl_bypassCache = true;
  wchar_t sys[MAX_PATH];
  GetSystemDirectoryW(sys, MAX_PATH);
  HMODULE dinput = LoadLibraryW((std::wstring(sys) + L"\\dinput8.dll").c_str());
  auto create = dinput ? reinterpret_cast<decltype(&DirectInput8Create)>(GetProcAddress(dinput, "DirectInput8Create"))
                       : nullptr;
  if (!create) {
    LOG("Controller: no se encontró DirectInput8Create en System32, fix de controles desactivado");
    return 0;
  }

  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("Controller: MH_Initialize falló (%s)", MH_StatusToString(mh));
    return 0;
  }
  const bool a = VarA::Setup(create, IID_IDirectInput8A, "A");
  const bool w = VarW::Setup(create, IID_IDirectInput8W, "W");
  if (!a && !w) return 0;

  // Registrar avisos antes de la primera enumeración: así no se pierde un
  // control que se conecte justo en medio.
  RegisterNotify(kHidInterface, "HID");
  RegisterNotify(kXusbInterface, "XUSB");
  Update("inicio");
  LOG("Controller: fix de controles activo (EnumDevices GAMECTRL en caché, se actualiza %lu ms después del "
      "último cambio de dispositivo)", g_settleMs);

  return Loop();
}

void OnSettle(int32_t v, void*) { g_settleMs = static_cast<DWORD>(v); }

void RegisterOptions(bool cache) {
  if (!BarrelHasOptions(g_api)) return;
  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = "Controller";
  o.section = L"BarrelFix";
  o.type = BARREL_OPTION_BOOL;
  o.flags = BARREL_OPTION_RESTART;
  o.label = "Controller fix";
  o.help = "Stops the stutter every second with no controller.";
  o.key = L"ControllerScanCache";
  o.value = cache;
  g_api->AddOption(&o);
  if (!cache) return;
  o.type = BARREL_OPTION_INT;
  o.flags = 0;
  o.label = "Settle time (ms)";
  o.help = "Wait after plugging a controller (BetterJoy, DS4Windows).";
  o.key = L"ControllerSettleMs";
  o.value = static_cast<int32_t>(g_settleMs);
  o.minValue = 300;
  o.maxValue = 10000;
  o.step = 100;
  o.onChange = &OnSettle;
  g_api->AddOption(&o);
}

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  if (!GetPrivateProfileIntW(L"BarrelFix", L"ControllerScanCache", 1, ini.c_str())) {
    LOG("Controller: ControllerScanCache=0 en el ini, fix de controles desactivado");
    RegisterOptions(false);
    return;
  }
  const UINT settle = GetPrivateProfileIntW(L"BarrelFix", L"ControllerSettleMs", 3000, ini.c_str());
  g_settleMs = settle < 300 ? 300 : settle > 10000 ? 10000 : settle;
  RegisterOptions(true);
  g_changed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  // La enumeración inicial (~100 ms) va en el hilo: no retrasa el arranque.
  if (HANDLE t = CreateThread(nullptr, 0, &Worker, nullptr, 0, nullptr)) CloseHandle(t);
}
