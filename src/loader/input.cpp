#include "input.h"

#include "mousehide.h"

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <xinput.h>

#include <MinHook.h>

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <mutex>
#include <string>

#include "diag.h"
#include "game.h"
#include "log.h"
#include "options.h"
#include "padcombo.h"

namespace barrel::input {
namespace {

std::atomic<bool> g_block{false};
bool g_textMode = false;  // hilo de render
std::atomic<int> g_wheel{0};
MouseHide g_hide;  // el puntero no elige filas mientras se usan teclas, mando o rueda
// Con el mando, el puntero no se ve en el menú; vuelve al mover el ratón.
std::atomic<bool> g_padCursor{false};
// En el juego (F10 cerrado), igual: mando = puntero escondido; ratón de verdad = vuelve.
std::atomic<bool> g_gameHide{false};
std::atomic<uint32_t> g_gameMark{0};
std::atomic<HWND> g_cursorHwnd{nullptr};
bool CursorHidden() {
  return g_gameHide.load(std::memory_order_relaxed) ||
         (g_block.load(std::memory_order_relaxed) && g_padCursor.load(std::memory_order_relaxed));
}
void AskCursor() {
  if (HWND h = g_cursorHwnd.load())
    PostMessageW(h, WM_SETCURSOR, reinterpret_cast<WPARAM>(h), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
}
using SetCursor_t = HCURSOR(WINAPI*)(HCURSOR);
SetCursor_t oSetCursor = nullptr;
// El juego vuelve a poner el puntero por su cuenta: con el menú abierto y el
// mando en uso, cualquier puntero que ponga se cambia por ninguno.
std::atomic<uint32_t> g_cursorBlocked{0};  // punteros que el juego quiso poner y no se dejaron
HCURSOR WINAPI HkSetCursor(HCURSOR c) {
  if (c && CursorHidden()) {
    c = nullptr;
    g_cursorBlocked.fetch_add(1);
  }
  return oSetCursor(c);
}
// Solo el ratón de verdad cuenta: lo que el juego o Steam mueven por su cuenta
// (SetCursorPos, entrada simulada) no vuelve a mostrar el puntero.
// g_realMouse suma los pixeles que se movió (cada paso, hasta 40) y 1000 por clic.
std::atomic<uint32_t> g_realMouse{0};
std::atomic<uint32_t> g_fakeMouse{0};  // eventos simulados (Steam, otro programa), que no cuentan
uint32_t g_mouseMark = 0;
POINT g_llLast{};
bool g_llHave = false;
LRESULT CALLBACK LowMouse(int code, WPARAM w, LPARAM l) {
  if (code == HC_ACTION) {
    const auto* m = reinterpret_cast<const MSLLHOOKSTRUCT*>(l);
    if (m->flags & (LLMHF_INJECTED | LLMHF_LOWER_IL_INJECTED)) {
      g_fakeMouse.fetch_add(1);
    } else if (w == WM_MOUSEMOVE) {
      if (g_llHave) {
        const long dx = labs(m->pt.x - g_llLast.x), dy = labs(m->pt.y - g_llLast.y);
        g_realMouse.fetch_add(static_cast<uint32_t>((dx < 40 ? dx : 40) + (dy < 40 ? dy : 40)));
      }
      g_llLast = m->pt;
      g_llHave = true;
    } else if (w == WM_LBUTTONDOWN || w == WM_RBUTTONDOWN || w == WM_MBUTTONDOWN) {
      g_realMouse.fetch_add(1000);
    }
    if (g_gameHide.load(std::memory_order_relaxed) && g_realMouse.load() - g_gameMark.load() >= 30) {
      g_gameHide.store(false);
      AskCursor();
    }
  }
  return CallNextHookEx(nullptr, code, w, l);
}
DWORD WINAPI MouseThread(LPVOID) {
  if (!SetWindowsHookExW(WH_MOUSE_LL, &LowMouse, GetModuleHandleW(nullptr), 0)) {
    log::Write("menú: no se pudo vigilar el ratón (%lu)", GetLastError());
    return 0;
  }
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
  }
  return 0;
}
WNDPROC g_prevProc = nullptr;
HWND g_hwnd = nullptr;

// --- Regreso a la ventana ---
// En ventana, el juego suelta el ratón al perder el foco (se ve el cursor de
// Windows y el ratón no mueve ni elige nada) y solo lo vuelve a tomar con un
// WM_LBUTTONDOWN en su WndProc; en pantalla completa lo toma al activarse. Ese
// clic también lo leen los menús (por DirectInput) y elegía lo resaltado. Aquí:
//   - Al regresar, con el puntero dentro de la ventana, se le manda a su WndProc
//     ese WM_LBUTTONDOWN (solo el mensaje: DirectInput no ve ningún botón). Si el
//     puntero está fuera (barra de tareas, título), se manda en cuanto entra.
//   - El clic con que se regresa a la ventana no llega al juego ni al menú F10:
//     sus mensajes se tiran y DirectInput ve los botones sueltos hasta soltarlo.
//   - Al arrancar se hace lo mismo, y también si jugando el puntero queda a la vista.
std::atomic<bool> g_needGrab{false};  // perdió el foco y el juego no ha vuelto a tomar el ratón
std::atomic<bool> g_swallow{false};
std::atomic<ULONGLONG> g_swallowAt{0};
bool g_sizeMove = false;  // hilo de la ventana
GrabWatch g_watch;        // hilo de la ventana
RECT g_menuClip{};        // dónde tenía el juego encerrado el ratón al abrir F10
bool g_haveMenuClip = false;
UINT g_msgGrab = 0;
std::atomic<void*> g_mouseDev{nullptr};  // el ratón de DirectInput del juego

bool MouseButtonsDown() {
  for (int vk : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2})
    if (GetAsyncKeyState(vk) & 0x8000) return true;
  return false;
}
// true mientras siga apretado el clic del regreso (y 300 ms, por si su mensaje llega después).
bool Swallowing() {
  if (!g_swallow.load(std::memory_order_relaxed)) return false;
  if (MouseButtonsDown() || GetTickCount64() - g_swallowAt.load() < 300) return true;
  if (g_swallow.exchange(false)) log::Write("regreso: clic del regreso soltado");
  return false;
}
bool IsButtonMsg(UINT m) {
  return (m >= WM_LBUTTONDOWN && m <= WM_MBUTTONDBLCLK) || (m >= WM_XBUTTONDOWN && m <= WM_XBUTTONDBLCLK);
}
bool WinCursorShown() {
  CURSORINFO ci{sizeof ci};
  return GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING);
}
void TryGrab(HWND h) {
  if (!g_needGrab.load() || g_sizeMove || GetForegroundWindow() != h || IsIconic(h)) return;
  POINT p{};
  RECT rc{};
  if (!GetCursorPos(&p) || !ScreenToClient(h, &p) || !GetClientRect(h, &rc) || !PtInRect(&rc, p)) return;
  g_needGrab = false;
  const bool before = WinCursorShown();
  CallWindowProcA(g_prevProc, h, WM_LBUTTONDOWN, 0, MAKELPARAM(p.x, p.y));
  RECT clip{};
  GetClipCursor(&clip);
  log::Write("regreso: clic de aviso al WndProc del juego; cursor de Windows %s -> %s, ClipCursor %ldx%ld",
             before ? "visible" : "escondido", WinCursorShown() ? "visible" : "escondido", clip.right - clip.left,
             clip.bottom - clip.top);
}
void DropMouseButtons(DWORD cb, LPDIDEVICEOBJECTDATA data, DWORD* n) {
  if (!data || !n || cb < sizeof(DIDEVICEOBJECTDATA)) return;
  auto* b = reinterpret_cast<uint8_t*>(data);
  DWORD k = 0;
  for (DWORD i = 0; i < *n; ++i) {
    const auto* e = reinterpret_cast<const DIDEVICEOBJECTDATA*>(b + i * cb);
    if (e->dwOfs >= DIMOFS_BUTTON0 && e->dwOfs <= DIMOFS_BUTTON7) continue;
    if (k != i) memmove(b + k * cb, e, cb);
    ++k;
  }
  *n = k;
}

using XInputGetState_t = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
XInputGetState_t oXInputGetState = nullptr;
XInputGetState_t oXInputGetStateEx = nullptr;  // ordinal 100 (con el botón Guide)
using GetDeviceState_t = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPVOID);
using GetDeviceData_t = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
GetDeviceState_t oGetDeviceState = nullptr;
GetDeviceData_t oGetDeviceData = nullptr;

// true si quedó enganchada por el menú; *viaDiag si ya la tenía diag (que
// entonces llama a los filtros de abajo después del original).
bool Hook(void* target, void* detour, void** orig, const char* what, bool* viaDiag) {
  if (!target) return false;
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st == MH_ERROR_ALREADY_CREATED && diag::Enabled()) {
    *viaDiag = true;
    log::Write("menú: %s ya lo engancha diag; diag le pasa las llamadas al menú", what);
    return false;
  }
  if (st != MH_OK) log::Write("menú: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
  return st == MH_OK;
}

// Filtros compartidos por los ganchos propios y los de diag.
// El menú lee el mando por la misma función que filtra (la suya o la de
// diag): en ese hilo y en ese momento no se filtra.
thread_local bool tl_menuReads = false;

std::atomic<uint16_t> g_comboMask{0};
std::atomic<bool> g_comboHit{false};
std::mutex g_comboLock;  // el juego y algún plugin pueden leer el mando en hilos distintos
PadCombo g_combo[XUSER_MAX_COUNT];

void FilterPad(DWORD pad, DWORD r, void* s) {
  if (tl_menuReads || r != ERROR_SUCCESS || !s || pad >= XUSER_MAX_COUNT) return;
  auto* st = static_cast<XINPUT_STATE*>(s);
  const uint16_t mask = g_comboMask.load(std::memory_order_relaxed);
  const ULONGLONG now = GetTickCount64();
  std::lock_guard<std::mutex> lock(g_comboLock);
  if (g_block.load(std::memory_order_relaxed)) {
    g_combo[pad].Reset(mask, st->Gamepad.wButtons, now);
    ZeroMemory(&st->Gamepad, sizeof(XINPUT_GAMEPAD));
  } else {
    const XINPUT_GAMEPAD& g = st->Gamepad;
    const int dead = 8000;
    if (g.wButtons || abs(g.sThumbLX) > dead || abs(g.sThumbLY) > dead || abs(g.sThumbRX) > dead ||
        abs(g.sThumbRY) > dead || g.bLeftTrigger > 60 || g.bRightTrigger > 60) {
      g_gameMark.store(g_realMouse.load());
      if (!g_gameHide.exchange(true)) AskCursor();
    }
    bool hit = false;
    st->Gamepad.wButtons = g_combo[pad].Filter(mask, st->Gamepad.wButtons, now, &hit);
    if (hit) g_comboHit.store(true);
  }
  st->dwPacketNumber += g_combo[pad].changes();
}
void FilterState(HRESULT hr, DWORD cb, void* data) {
  // Los ejes de un mando DirectInput en reposo no son 0, pero el juego solo
  // usa teclado (256) y ratón (DIMOUSESTATE/2) por DirectInput.
  if (!SUCCEEDED(hr) || !data) return;
  if (g_block.load(std::memory_order_relaxed)) {
    ZeroMemory(data, cb);
  } else if ((cb == sizeof(DIMOUSESTATE) || cb == sizeof(DIMOUSESTATE2)) && Swallowing()) {
    constexpr DWORD at = offsetof(DIMOUSESTATE, rgbButtons);
    ZeroMemory(static_cast<uint8_t*>(data) + at, cb - at);
  }
}
void FilterData(HRESULT hr, DWORD* inOut) {
  if (SUCCEEDED(hr) && inOut && g_block.load(std::memory_order_relaxed)) *inOut = 0;
}

// Para leer el mando en el menú: el trampolín del gancho propio o, si lo
// tiene diag, la función enganchada (tl_menuReads evita el filtro).
XInputGetState_t g_readPad = nullptr;

DWORD WINAPI HkXInputGetState(DWORD i, XINPUT_STATE* s) {
  const DWORD r = oXInputGetState(i, s);
  FilterPad(i, r, s);
  return r;
}
DWORD WINAPI HkXInputGetStateEx(DWORD i, XINPUT_STATE* s) {
  const DWORD r = oXInputGetStateEx(i, s);
  FilterPad(i, r, s);
  return r;
}

HRESULT STDMETHODCALLTYPE HkGetDeviceState(IDirectInputDevice8A* self, DWORD cb, LPVOID data) {
  const HRESULT hr = oGetDeviceState(self, cb, data);
  if (cb == sizeof(DIMOUSESTATE) || cb == sizeof(DIMOUSESTATE2)) g_mouseDev.store(self, std::memory_order_relaxed);
  FilterState(hr, cb, data);
  return hr;
}

HRESULT STDMETHODCALLTYPE HkGetDeviceData(IDirectInputDevice8A* self, DWORD cb, LPDIDEVICEOBJECTDATA data,
                                          LPDWORD inOut, DWORD flags) {
  const HRESULT hr = oGetDeviceData(self, cb, data, inOut, flags);
  FilterData(hr, inOut);
  if (SUCCEEDED(hr) && self == g_mouseDev.load(std::memory_order_relaxed) && Swallowing())
    DropMouseButtons(cb, data, inOut);
  return hr;
}

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == g_msgGrab && g_msgGrab) {
    TryGrab(h);
    return 0;
  }
  switch (m) {
    case WM_ACTIVATE:
      if (LOWORD(w) == WA_INACTIVE) {
        if (!g_needGrab.exchange(true)) log::Write("regreso: la ventana perdió el foco");
      } else {
        if (LOWORD(w) == WA_CLICKACTIVE) {
          g_swallowAt.store(GetTickCount64());
          g_swallow.store(true);
        }
        g_watch.Reset();
        if (g_needGrab.load()) {
          log::Write("regreso: ventana activa otra vez (%s)", LOWORD(w) == WA_CLICKACTIVE ? "con clic" : "sin clic");
          PostMessageW(h, g_msgGrab, 0, 0);  // cuando ya esté al frente y restaurada
        }
      }
      break;
    case WM_ENTERSIZEMOVE:
      g_sizeMove = true;
      break;
    case WM_EXITSIZEMOVE:
      g_sizeMove = false;
      break;
    case WM_MOUSEMOVE:
      if (g_needGrab.load(std::memory_order_relaxed)) {
        TryGrab(h);
      } else if (g_watch.Want(WinCursorShown(), g_block.load(std::memory_order_relaxed), GetTickCount64())) {
        g_needGrab = true;
        TryGrab(h);
      }
      break;
  }
  if (IsButtonMsg(m) && Swallowing()) return 0;
  if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT && CursorHidden()) {
    SetCursor(nullptr);
    return TRUE;
  }
  if (m == WM_MOUSEWHEEL) g_wheel.fetch_add(GET_WHEEL_DELTA_WPARAM(w));
  if (g_block.load(std::memory_order_relaxed)) {
    const bool altF4 = m == WM_SYSKEYDOWN && w == VK_F4;
    if (!altF4 && ((m >= WM_KEYFIRST && m <= WM_KEYLAST) || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) ||
                   m == WM_INPUT))
      return m == WM_INPUT ? DefWindowProcA(h, m, w, l) : 0;
  }
  return CallWindowProcA(g_prevProc, h, m, w, l);
}

DWORD WINAPI InstallThread(LPVOID) {
  if (HANDLE t = CreateThread(nullptr, 0, &MouseThread, nullptr, 0, nullptr)) CloseHandle(t);
  if (HMODULE u = GetModuleHandleW(L"user32.dll")) {
    bool viaDiag = false;
    Hook(reinterpret_cast<void*>(GetProcAddress(u, "SetCursor")), reinterpret_cast<void*>(&HkSetCursor),
         reinterpret_cast<void**>(&oSetCursor), "SetCursor", &viaDiag);
  }
  bool padViaDiag = false, diViaDiag = false;
  // XInput 1.3 (el que importa el juego, por ordinal).
  if (HMODULE x = LoadLibraryW(L"xinput1_3.dll")) {
    Hook(reinterpret_cast<void*>(GetProcAddress(x, "XInputGetState")), reinterpret_cast<void*>(&HkXInputGetState),
         reinterpret_cast<void**>(&oXInputGetState), "XInputGetState", &padViaDiag);
    Hook(reinterpret_cast<void*>(GetProcAddress(x, MAKEINTRESOURCEA(100))),
         reinterpret_cast<void*>(&HkXInputGetStateEx), reinterpret_cast<void**>(&oXInputGetStateEx),
         "XInputGetStateEx", &padViaDiag);
  } else {
    log::Write("menú: no se pudo cargar xinput1_3.dll");
  }

  // DirectInput: un teclado de prueba para llegar a su vtable (la misma
  // implementación sirve al ratón).
  wchar_t sys[MAX_PATH];
  GetSystemDirectoryW(sys, MAX_PATH);
  HMODULE dinput = LoadLibraryW((std::wstring(sys) + L"\\dinput8.dll").c_str());
  auto create = dinput ? reinterpret_cast<decltype(&DirectInput8Create)>(GetProcAddress(dinput, "DirectInput8Create"))
                       : nullptr;
  IDirectInput8A* di = nullptr;
  if (create && SUCCEEDED(create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8A,
                                 reinterpret_cast<void**>(&di), nullptr)) && di) {
    IDirectInputDevice8A* kb = nullptr;
    if (SUCCEEDED(di->CreateDevice(GUID_SysKeyboard, &kb, nullptr)) && kb) {
      void** vt = *reinterpret_cast<void***>(kb);
      Hook(vt[9], reinterpret_cast<void*>(&HkGetDeviceState), reinterpret_cast<void**>(&oGetDeviceState),
           "IDirectInputDevice8A::GetDeviceState", &diViaDiag);
      Hook(vt[10], reinterpret_cast<void*>(&HkGetDeviceData), reinterpret_cast<void**>(&oGetDeviceData),
           "IDirectInputDevice8A::GetDeviceData", &diViaDiag);
      kb->Release();
    }
    di->Release();
  } else {
    log::Write("menú: DirectInput8Create falló; el juego seguirá viendo el teclado con el menú abierto");
  }
  if (padViaDiag || diViaDiag) {
    diag::MenuHooks h{};
    if (padViaDiag) h.xinput = &FilterPad;
    if (diViaDiag) {
      h.diState = &FilterState;
      h.diData = &FilterData;
    }
    diag::SetMenuHooks(h);
  }
  g_readPad = oXInputGetState;
  if (!g_readPad)
    if (HMODULE x = GetModuleHandleW(L"xinput1_3.dll"))
      g_readPad = reinterpret_cast<XInputGetState_t>(GetProcAddress(x, "XInputGetState"));
  log::Write("menú: bloqueo de entrada listo (XInput %s, DirectInput %s)",
             oXInputGetState ? "sí" : padViaDiag ? "vía diag" : "no",
             oGetDeviceState ? "sí" : diViaDiag ? "vía diag" : "no");
  return 0;
}

// --- Lectura para el menú ---

uint32_t g_prev = 0;
ULONGLONG g_repeatAt = 0;
bool g_vkPrev[256] = {};
POINT g_lastMouse{-1, -1};
bool g_iniDecides = false;     // Setting.ini, por si no se encuentra la opción en el juego
bool g_circleDecides = false;  // el botón de la derecha confirma

// Se puede cambiar con el juego abierto: se mira en cada cuadro.
bool CircleDecides() {
  // "Confirm button" de Controller manda también en este menú, en cuanto se cambia.
  for (const auto& o : options::All()) {
    if (o.plugin != "Controller" || o.key != L"ConfirmButton") continue;
    if (o.value >= 0 && o.value < static_cast<int32_t>(o.choiceValues.size())) {
      const std::wstring& v = o.choiceValues[o.value];
      if (_wcsicmp(v.c_str(), L"Right") == 0) return true;
      if (_wcsicmp(v.c_str(), L"Bottom") == 0) return false;
    }
    break;
  }
  const int live = game::CircleDecides();
  return live < 0 ? g_iniDecides : live != 0;
}

bool Fg(HWND hwnd) { return hwnd && GetForegroundWindow() == hwnd; }

}  // namespace

void InstallHooks() {
  if (HANDLE t = CreateThread(nullptr, 0, &InstallThread, nullptr, 0, nullptr)) CloseHandle(t);
}

void AttachWindow(HWND hwnd) {
  if (!hwnd || g_hwnd == hwnd) return;
  g_hwnd = hwnd;
  g_cursorHwnd.store(hwnd);
  g_msgGrab = RegisterWindowMessageW(L"BarrelLoader.Input.Grab");
  g_prevProc = reinterpret_cast<WNDPROC>(
      SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WndProc)));
  log::Write("menú: ventana del juego %p subclaseada", static_cast<void*>(hwnd));
  g_needGrab = true;  // al arrancar en ventana el juego tampoco toma el ratón sin un clic
  PostMessageW(hwnd, g_msgGrab, 0, 0);
}

// El menú suelta el ratón para usar su puntero; al cerrarlo vuelve a donde lo tenía el juego.
void SetBlocking(bool on) {
  if (on && !g_block.load()) {
    RECT c{};
    g_haveMenuClip = GetClipCursor(&c) && c.right - c.left <= 2 && c.bottom - c.top <= 2;
    g_menuClip = c;
  } else if (!on && g_haveMenuClip) {
    g_haveMenuClip = false;
    RECT rc{};
    POINT p{g_menuClip.left, g_menuClip.top};
    if (Fg(g_hwnd) && GetClientRect(g_hwnd, &rc) && ScreenToClient(g_hwnd, &p)) {
      if (!PtInRect(&rc, p)) p = {(rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2};  // cambió la ventana
      ClientToScreen(g_hwnd, &p);
      const RECT at{p.x, p.y, p.x, p.y};
      ClipCursor(&at);
    }
  }
  g_block.store(on);
}

void SetPadCombo(uint16_t mask) { g_comboMask.store(mask); }
bool TakePadCombo() { return g_comboHit.exchange(false); }

bool KeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

static uint32_t ReadButtons(HWND hwnd) {
  uint32_t b = 0;
  if (Fg(hwnd)) {
    auto k = [](int vk) { return KeyDown(vk); };
    const bool t = g_textMode;  // las letras escriben
    const bool sw = Swallowing();  // el clic con que se regresó a la ventana no cuenta
    if (k(VK_UP) || (!t && k('W'))) b |= kUp;
    if (k(VK_DOWN) || (!t && k('S'))) b |= kDown;
    if (k(VK_LEFT) || (!t && k('A'))) b |= kLeft;
    if (k(VK_RIGHT) || (!t && k('D'))) b |= kRight;
    if (k(VK_RETURN) || (!t && k(VK_SPACE))) b |= kAccept;
    if (k(VK_ESCAPE) || (!t && k(VK_BACK)) || (!sw && k(VK_RBUTTON))) b |= kBack;
    if ((!t && k('Q')) || k(VK_PRIOR)) b |= kPrevPage;
    if ((!t && k('E')) || k(VK_NEXT)) b |= kNextPage;
    if (!sw && k(VK_LBUTTON)) b |= kClick;
  }
  if (g_readPad) {
    for (DWORD i = 0; i < 4; ++i) {
      XINPUT_STATE s{};
      tl_menuReads = true;
      const DWORD r = g_readPad(i, &s);
      tl_menuReads = false;
      if (r != ERROR_SUCCESS) continue;
      const XINPUT_GAMEPAD& g = s.Gamepad;
      const int dead = 16000;
      if ((g.wButtons & XINPUT_GAMEPAD_DPAD_UP) || g.sThumbLY > dead) b |= kUp;
      if ((g.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) || g.sThumbLY < -dead) b |= kDown;
      if ((g.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) || g.sThumbLX < -dead) b |= kLeft;
      if ((g.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) || g.sThumbLX > dead) b |= kRight;
      if (g.wButtons) b |= kPadHeld;
      if (g.wButtons || abs(g.sThumbLX) > dead || abs(g.sThumbLY) > dead || abs(g.sThumbRX) > dead ||
          abs(g.sThumbRY) > dead)
        b |= kPadUsed;
      const WORD combo = g_comboMask.load(std::memory_order_relaxed);
      if (combo && (g.wButtons & combo) == combo) b |= kPadCombo;
      // Igual que el juego: con IS_CIRCLE_DECIDE el botón de la derecha confirma.
      const WORD ok = g_circleDecides ? XINPUT_GAMEPAD_B : XINPUT_GAMEPAD_A;
      const WORD back = g_circleDecides ? XINPUT_GAMEPAD_A : XINPUT_GAMEPAD_B;
      if (g.wButtons & ok) b |= kAccept;
      if (g.wButtons & back) b |= kBack;
      // Start también es atrás, salvo si es parte de la combinación: al
      // apretarla para cerrar, regresaría a la lista antes de cerrar.
      if ((g.wButtons & XINPUT_GAMEPAD_START) && !(combo & XINPUT_GAMEPAD_START)) b |= kBack;
      if (g.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) b |= kPrevPage;
      if (g.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) b |= kNextPage;
    }
  }
  return b;
}

void ResetEdges(HWND hwnd) {
  // Opción de botones japoneses del juego (Setting.ini [Input] IS_CIRCLE_DECIDE).
  if (const std::wstring ini = game::SettingIni(); !ini.empty()) {
    g_iniDecides = GetPrivateProfileIntW(L"Input", L"IS_CIRCLE_DECIDE", 0, ini.c_str()) != 0;
  }
  g_circleDecides = CircleDecides();
  g_prev = ReadButtons(hwnd);
  // Al abrir, el puntero no se ve; sale solo cuando se mueve el ratón de verdad.
  g_padCursor.store(true);
  log::Write("menú: puntero escondido al abrir");
  g_mouseMark = g_realMouse.load();
  PostMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
  g_comboHit.store(false);
  for (int vk = 0; vk < 256; ++vk) g_vkPrev[vk] = KeyDown(vk);
  g_wheel.store(0);
  g_hide = {};
  // Lo que se movió el ratón jugando no cuenta: al abrir, la selección se queda.
  if (POINT p; GetCursorPos(&p) && ScreenToClient(hwnd, &p)) g_lastMouse = p;
  g_repeatAt = GetTickCount64() + 400;
}

bool AnythingHeld() { return ReadButtons(g_hwnd) != 0; }

void SetTextMode(bool on) { g_textMode = on; }

State Poll(HWND hwnd, int bbW, int bbH) {
  State s;
  // Si se acaba de cambiar el botón que confirma, el que sigue apretado no
  // cuenta como recién apretado con su papel nuevo (cerraría el menú).
  const bool decides = CircleDecides();
  const bool swapped = decides != g_circleDecides;
  g_circleDecides = decides;
  s.down = ReadButtons(hwnd);
  if (swapped) g_prev = s.down;
  s.pressed = s.down & ~g_prev;
  const ULONGLONG now = GetTickCount64();
  // En las listas (modo texto) también se repiten las páginas.
  const uint32_t kDirs = kUp | kDown | kLeft | kRight | (g_textMode ? kPrevPage | kNextPage : 0u);
  if (s.pressed & kDirs) {
    g_repeatAt = now + 400;
  } else if ((s.down & kDirs) && now >= g_repeatAt) {
    s.pressed |= s.down & kDirs;
    g_repeatAt = now + 70;
  }
  g_prev = s.down;

  const bool fg = Fg(hwnd);
  size_t nTyped = 0;
  for (int vk = 8; vk < 256; ++vk) {
    const bool d = fg && KeyDown(vk);
    if (g_textMode && d && !g_vkPrev[vk]) {
      if (vk == VK_BACK) s.erase = true;
      char c = 0;
      if (vk >= 'A' && vk <= 'Z') c = static_cast<char>(vk - 'A' + 'a');
      else if (vk >= '0' && vk <= '9') c = static_cast<char>(vk);
      else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) c = static_cast<char>('0' + vk - VK_NUMPAD0);
      else if (vk == VK_SPACE) c = ' ';
      if (c && nTyped + 1 < sizeof s.typed) s.typed[nTyped++] = c;
    }
    if (d && !g_vkPrev[vk] && !s.anyKey && vk != VK_LBUTTON && vk != VK_RBUTTON && vk != VK_MBUTTON &&
        !(vk >= VK_SHIFT && vk <= VK_MENU) && !(vk >= VK_LSHIFT && vk <= VK_RMENU))
      s.anyKey = vk;
    g_vkPrev[vk] = d;
  }

  POINT p{};
  RECT rc;
  if (fg && GetCursorPos(&p) && ScreenToClient(hwnd, &p) && GetClientRect(hwnd, &rc) && rc.right > 0 &&
      rc.bottom > 0) {
    s.mouseX = static_cast<float>(p.x) * bbW / rc.right;
    s.mouseY = static_cast<float>(p.y) * bbH / rc.bottom;
    s.mouseMoved = p.x != g_lastMouse.x || p.y != g_lastMouse.y;
    g_lastMouse = p;
  }
  // Mando: el puntero se esconde. Ratón movido de verdad (o clic): vuelve.
  {
    const bool was = g_padCursor.load();
    bool hide = was;
    if (s.down & kPadUsed) {
      hide = true;
      g_mouseMark = g_realMouse.load();
    } else if (was && g_realMouse.load() - g_mouseMark >= 30) {
      hide = false;  // el ratón de verdad se movió (30 pixeles) o hizo clic
    }
    if (hide != was) {
      g_padCursor.store(hide);
      if (hide) log::Write("menú: puntero escondido (mando)");
      else
        log::Write("menú: puntero visible (ratón de verdad: %u; simulados: %u)", g_realMouse.load() - g_mouseMark,
                   g_fakeMouse.load());
      PostMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    }
    // Escondido pero Windows lo sigue enseñando: se vuelve a pedir, y se anota una vez.
    static ULONGLONG s_lastAsk = 0;
    static bool s_told = false;
    if (hide && now - s_lastAsk >= 100) {
      CURSORINFO ci{sizeof ci};
      if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING) && ci.hCursor) {
        s_lastAsk = now;
        PostMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        if (!s_told) {
          s_told = true;
          log::Write("menú: el puntero seguía visible estando escondido (bloqueados del juego: %u)",
                     g_cursorBlocked.load());
        }
      }
    }
    if (!hide) s_told = false;
    // El menú dibuja su propio puntero (el del juego): escondido, no se dibuja ni elige filas.
    if (hide) {
      s.mouseX = s.mouseY = -1;
      s.mouseMoved = false;
    }
  }
  s.wheel = g_wheel.exchange(0) / WHEEL_DELTA;
  const bool keys = (s.pressed & (kDirs | kPrevPage | kNextPage)) != 0;
  const bool was = g_hide.hidden;
  if (s.mouseX >= 0 && !(s.down & kClick)) {
    const bool counts = g_hide.Update(p.x, p.y, keys, s.wheel != 0, now);
    if (counts && was) s.mouseMoved = true;  // de regreso: selecciona donde está
  }
  if (g_hide.hidden) {
    s.mouseMoved = false;
    if (s.pressed & kClick) g_hide.hidden = false;  // el clic cae donde está el puntero
  }
  return s;
}

}  // namespace barrel::input
