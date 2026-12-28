// Cámara con ratón igual a cualquier FPS (Firis, Lydie & Suelle y Sophie).
// Era parte de FrameLimit; ahora va en los Fixes de cada juego. Sigue leyendo
// [FrameLimit] MouseCameraFix de BarrelLoader.ini.
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <string>

#include "barrel.h"
#include "aob.h"

namespace {

const BarrelAPI* g_api = nullptr;
#define LOG(...) g_api->Log(__VA_ARGS__)

uint8_t* g_base = nullptr;

unsigned long long Rva(const void* p) {
  return static_cast<unsigned long long>(static_cast<const uint8_t*>(p) - g_base);
}

bool Hook(void* target, void* detour, void** orig, const char* what) {
  MH_STATUS st = MH_CreateHook(target, detour, orig);
  if (st == MH_OK) st = MH_EnableHook(target);
  if (st != MH_OK) {
    LOG("MouseCamera: no se pudo enganchar %s (%s)", what, MH_StatusToString(st));
    return false;
  }
  return true;
}

// Inicio de la función que contiene `p`, con la tabla de excepciones del exe
// (siguiendo los fragmentos encadenados).
uint8_t* FunctionStart(uint8_t* p) {
  DWORD64 base = 0;
  PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(p), &base, nullptr);
  for (int i = 0; rf && i < 8; ++i) {
    const uint8_t* ui = reinterpret_cast<const uint8_t*>(base + rf->UnwindData);
    if (!((ui[0] >> 3) & UNW_FLAG_CHAININFO)) return reinterpret_cast<uint8_t*>(base + rf->BeginAddress);
    const unsigned codes = ui[2];
    rf = reinterpret_cast<PRUNTIME_FUNCTION>(const_cast<uint8_t*>(ui) + 4 + ((codes + 1) & ~1u) * 2);
  }
  return nullptr;
}

// ---------------------------------------------------------------------------
// Cámara con ratón
// ---------------------------------------------------------------------------
// El ratón llega por DirectInput una vez por cuadro: lX/lY ya son todo lo que
// se movió en ese cuadro. Pero la cámara a pie (exe+0x351290) y otro giro de
// cámara (exe+0x98630) lo tratan como un stick: giro = delta * velocidad * dt.
// Con el delta ya proporcional a la duración del cuadro, el giro por segundo
// queda proporcional a dt: a 30 FPS gira el doble que a 60, a 240 la cuarta
// parte. Mientras esas dos funciones piden el delta (exe+0x5CDAF0), se
// multiplica por (1/60)/dt, así cada pixel de ratón gira lo mismo que a 60
// FPS. El cursor de los menús no pasa por aquí y no cambia.
// En Sophie: getter exe+0x5E9790, cámara a pie exe+0x37CB00 y giro
// exe+0x862D0, con los mismos argumentos.
std::atomic<bool> g_mouseFix{true};  // MouseCameraFix
thread_local float t_mouseDt = 0.0f;   // dt de la función de cámara en curso
thread_local float* t_carry = nullptr;  // sobrante de redondeo de esa función
float g_carryField[2] = {}, g_carryYaw[2] = {};

using GetMouseDelta_t = void (*)(int* dx, int* dy);
using FieldCam_t = uint8_t (*)(void* self, float dt, float b);
using YawCam_t = uint64_t (*)(void* a, float dt, void* obj);
GetMouseDelta_t oGetMouseDelta = nullptr;
FieldCam_t oFieldCam = nullptr;
YawCam_t oYawCam = nullptr;

void ScaleDelta(int* v, float& carry, float f) {
  if (!*v) {
    carry = 0.0f;
    return;
  }
  const float s = static_cast<float>(*v) * f + carry;
  const int out = static_cast<int>(s);  // hacia cero; lo que sobra va al siguiente cuadro
  carry = s - static_cast<float>(out);
  *v = out;
}

void HkGetMouseDelta(int* dx, int* dy) {
  oGetMouseDelta(dx, dy);
  const float dt = t_mouseDt;
  if (!t_carry || !g_mouseFix.load(std::memory_order_relaxed) || !(dt > 0.0005f && dt < 0.25f)) return;
  const float f = (1.0f / 60.0f) / dt;
  ScaleDelta(dx, t_carry[0], f);
  ScaleDelta(dy, t_carry[1], f);
}

struct MouseScope {
  float prevDt;
  float* prevCarry;
  MouseScope(float dt, float* carry) : prevDt(t_mouseDt), prevCarry(t_carry) {
    t_mouseDt = dt;
    t_carry = carry;
  }
  ~MouseScope() {
    t_mouseDt = prevDt;
    t_carry = prevCarry;
  }
};

uint8_t HkFieldCam(void* self, float dt, float b) {
  MouseScope s(dt, g_carryField);
  return oFieldCam(self, dt, b);
}

uint64_t HkYawCam(void* a, float dt, void* obj) {
  MouseScope s(dt, g_carryYaw);
  return oYawCam(a, dt, obj);
}

bool InstallMouseHooks() {
  // Getter del delta del ratón: lee [ratón+0x28] y [ratón+0x2C].
  uint8_t* getter = aob::FindUnique(
      "48 83 3D ?? ?? ?? ?? 00 4C 8B C1 74 ?? 0F B6 05 ?? ?? ?? ?? 84 C0 74 ?? 3C 01 75 ?? 38 05 ?? ?? ?? ?? 75 ?? "
      "48 8B 0D ?? ?? ?? ?? 48 85 C9 74 ?? 48 83 39 00 74 ?? 8B 41 28 41 89 00 8B 41 2C 89 02 C3");
  if (!getter) {
    LOG("MouseCamera: no encontré el delta del ratón; la cámara con ratón queda como en el juego");
    return false;
  }
  struct Site {
    const char* name;
    const char* pattern;
    const char* alt;  // el mismo sitio compilado con otros registros (Sophie), o nullptr
    int callAt;       // dónde está el E8 (igual en los dos)
    void* detour;
    void** orig;
    uint8_t* fn = nullptr;
  } sites[] = {
      // movaps xmm6,xmm2 / xor bpl,bpl (Firis) o xor r14b,r14b (Lydie) / call getter / xor r15b,r15b / call
      // Sophie: movaps xmm6,xmm2 / xor r14b,r14b / call getter / mov rdi,[rip] /
      // lea r12d,[rbp+1] / xor r15b,r15b
      {"cámara a pie", "0F 28 F2 ?? 32 ?? E8 ?? ?? ?? ?? 45 32 FF E8",
       "0F 28 F2 45 32 F6 E8 ?? ?? ?? ?? 48 8B 3D ?? ?? ?? ?? 44 8D 65 01 45 32 FF", 6,
       reinterpret_cast<void*>(&HkFieldCam), reinterpret_cast<void**>(&oFieldCam)},
      // movaps xmm6,xmm1 / mov rbx,r8 / call getter / movd xmm1,[rsp+48] / cvtdq2ps /
      // mulss xmm1,[pi/8] / mulss xmm1,xmm6 (dt)
      {"giro de cámara",
       "0F 28 F1 49 8B D8 E8 ?? ?? ?? ?? 66 0F 6E 4C 24 48 0F 5B C9 F3 0F 59 0D ?? ?? ?? ?? F3 0F 59 CE", nullptr, 6,
       reinterpret_cast<void*>(&HkYawCam), reinterpret_cast<void**>(&oYawCam)},
  };
  int ok = 0;
  for (Site& site : sites) {
    uint8_t* at = aob::FindUnique(site.pattern);
    if (!at && site.alt) at = aob::FindUnique(site.alt);
    if (!at || aob::Rel32(at + site.callAt + 1) != getter) {
      LOG("MouseCamera: no encontré la %s que lee el ratón", site.name);
      continue;
    }
    site.fn = FunctionStart(at);
    if (!site.fn || at - site.fn > 0x100) {
      LOG("MouseCamera: la %s en exe+0x%llX no tiene un inicio de función válido", site.name, Rva(at));
      site.fn = nullptr;
      continue;
    }
    ++ok;
  }
  if (!ok) return false;
  if (!Hook(getter, reinterpret_cast<void*>(&HkGetMouseDelta), reinterpret_cast<void**>(&oGetMouseDelta),
            "el delta del ratón"))
    return false;
  for (Site& site : sites) {
    if (site.fn && Hook(site.fn, site.detour, site.orig, site.name))
      LOG("MouseCamera: %s en exe+0x%llX (lee el ratón en exe+0x%llX): giro por pixel igual que a 60 FPS",
          site.name, Rva(site.fn), Rva(getter));
  }
  return true;
}

void OnMouseFix(int32_t v, void*) { g_mouseFix = v != 0; }

}  // namespace

extern "C" __declspec(dllexport) void BarrelPluginInit(const BarrelAPI* api) {
  if (!api || api->version < 1 || api->size < offsetof(BarrelAPI, diagnostics) + sizeof(bool)) return;
  g_api = api;
  g_base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  const std::wstring ini = std::wstring(api->gameDir) + L"BarrelLoader.ini";
  g_mouseFix = GetPrivateProfileIntW(L"FrameLimit", L"MouseCameraFix", 1, ini.c_str()) != 0;
  const MH_STATUS mh = MH_Initialize();
  if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
    LOG("MouseCamera: MH_Initialize falló (%s), no se hace nada", MH_StatusToString(mh));
    return;
  }
  if (!InstallMouseHooks() || !BarrelHasOptions(api)) return;
  BarrelOption o{};
  o.size = sizeof o;
  o.plugin = "MouseCamera";
  o.section = L"FrameLimit";
  o.type = BARREL_OPTION_BOOL;
  o.label = "Fix mouse camera";
  o.help = "Mouse camera turns the same at any FPS (as at 60).";
  o.key = L"MouseCameraFix";
  o.value = g_mouseFix.load() ? 1 : 0;
  o.onChange = &OnMouseFix;
  api->AddOption(&o);
}
