// Exports de dinput8.dll reenviados a la DLL real de System32.
#define DIRECTINPUT_VERSION 0x0800
#include "proxy.h"

#include <windows.h>
#include <dinput.h>
#include <intrin.h>

#include "diag.h"
#include "log.h"

#pragma intrinsic(_ReturnAddress)

namespace barrel::proxy {
namespace {

using DirectInput8Create_t = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
using DllCanUnloadNow_t = HRESULT(WINAPI*)();
using DllGetClassObject_t = HRESULT(WINAPI*)(REFCLSID, REFIID, LPVOID*);
using DllRegisterServer_t = HRESULT(WINAPI*)();
using GetdfDIJoystick_t = LPCDIDATAFORMAT(WINAPI*)();

INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;
HMODULE g_real = nullptr;
wchar_t g_path[MAX_PATH] = {};

DirectInput8Create_t pDirectInput8Create = nullptr;
DllCanUnloadNow_t pDllCanUnloadNow = nullptr;
DllGetClassObject_t pDllGetClassObject = nullptr;
DllRegisterServer_t pDllRegisterServer = nullptr;
DllRegisterServer_t pDllUnregisterServer = nullptr;
GetdfDIJoystick_t pGetdfDIJoystick = nullptr;

template <typename T>
void Resolve(T& fn, const char* name) {
  fn = reinterpret_cast<T>(GetProcAddress(g_real, name));
}

BOOL CALLBACK LoadReal(PINIT_ONCE, PVOID, PVOID*) {
  const UINT n = GetSystemDirectoryW(g_path, MAX_PATH);
  if (n == 0 || n > MAX_PATH - 16) return TRUE;
  wcscat_s(g_path, L"\\dinput8.dll");
  g_real = LoadLibraryW(g_path);
  if (!g_real) return TRUE;
  Resolve(pDirectInput8Create, "DirectInput8Create");
  Resolve(pDllCanUnloadNow, "DllCanUnloadNow");
  Resolve(pDllGetClassObject, "DllGetClassObject");
  Resolve(pDllRegisterServer, "DllRegisterServer");
  Resolve(pDllUnregisterServer, "DllUnregisterServer");
  Resolve(pGetdfDIJoystick, "GetdfDIJoystick");
  return TRUE;
}

}  // namespace

bool EnsureLoaded() {
  InitOnceExecuteOnce(&g_once, LoadReal, nullptr, nullptr);
  return g_real != nullptr;
}

const wchar_t* RealPath() { return g_path; }

}  // namespace barrel::proxy

using namespace barrel;

extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE hinst, DWORD version, REFIID riid,
                                                   LPVOID* out, LPUNKNOWN outer) {
  if (!proxy::EnsureLoaded() || !proxy::pDirectInput8Create) return DIERR_GENERIC;
  if (diag::Enabled())
    return diag::DirectInput8Create(proxy::pDirectInput8Create, _ReturnAddress(), hinst, version,
                                    riid, out, outer);
  return proxy::pDirectInput8Create(hinst, version, riid, out, outer);
}

extern "C" HRESULT WINAPI Proxy_DllCanUnloadNow() {
  if (!proxy::EnsureLoaded() || !proxy::pDllCanUnloadNow) return S_FALSE;
  return proxy::pDllCanUnloadNow();
}

extern "C" HRESULT WINAPI Proxy_DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* out) {
  if (!proxy::EnsureLoaded() || !proxy::pDllGetClassObject) return CLASS_E_CLASSNOTAVAILABLE;
  return proxy::pDllGetClassObject(clsid, riid, out);
}

extern "C" HRESULT WINAPI Proxy_DllRegisterServer() {
  if (!proxy::EnsureLoaded() || !proxy::pDllRegisterServer) return E_FAIL;
  return proxy::pDllRegisterServer();
}

extern "C" HRESULT WINAPI Proxy_DllUnregisterServer() {
  if (!proxy::EnsureLoaded() || !proxy::pDllUnregisterServer) return E_FAIL;
  return proxy::pDllUnregisterServer();
}

extern "C" LPCDIDATAFORMAT WINAPI Proxy_GetdfDIJoystick() {
  if (!proxy::EnsureLoaded() || !proxy::pGetdfDIJoystick) return nullptr;
  return proxy::pGetdfDIJoystick();
}
